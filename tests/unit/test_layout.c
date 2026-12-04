#include "layout.h"
#include "../support/check.h"

#include <stdint.h>
#include <string.h>

static void tree(const TbLayout_t *layout, int node, bool visited[TB_LAYOUT_NODES],
                 bool panes[TB_MAX_PANES])
{
    CHECK(node >= 0 && node < TB_LAYOUT_NODES && !visited[node]);
    visited[node] = true;
    const TbLayoutNode_t *n = &layout->nodes[node];
    CHECK(n->used);
    if (n->pane >= 0) {
        CHECK(n->pane < TB_MAX_PANES && !panes[n->pane]);
        panes[n->pane] = true;
    } else {
        CHECK(n->ratio > 0 && n->ratio < 10000);
        tree(layout, n->first, visited, panes);
        tree(layout, n->second, visited, panes);
    }
}

static void invariants(const TbLayout_t *layout, int focus)
{
    bool visited[TB_LAYOUT_NODES] = {false}, panes[TB_MAX_PANES] = {false};
    for (int i = 0; i < TB_DEFAULT_PANES; ++i) { tree(layout, layout->roots[i], visited, panes); }
    for (int i = 0; i < TB_LAYOUT_NODES; ++i) { CHECK(visited[i] == layout->nodes[i].used); }
    int live = 0, visible = 0, surface = 0;
    TbRect_t area = layout->area;
    for (int i = 0; i < TB_MAX_PANES; ++i) {
        CHECK(panes[i] == tb_layout_has_pane(layout, i));
        CHECK(panes[i] == (layout->identities[i] != 0));
        for (int j = 0; panes[i] && j < i; ++j) { CHECK(layout->identities[j] != layout->identities[i]); }
        if (panes[i]) { ++live; }
        TbRect_t r = layout->panes[i];
        if (r.w == 0 || r.h == 0) { continue; }
        CHECK(panes[i]);
        CHECK(r.x >= area.x && r.y >= area.y);
        CHECK(r.x + r.w <= area.x + area.w && r.y + r.h <= area.y + area.h);
        if (layout->tiled) { CHECK(r.w >= TB_MIN_PANE_WIDTH && r.h >= TB_MIN_PANE_HEIGHT); }
        else { CHECK(i == focus); }
        ++visible;
        surface += r.w * r.h;
        for (int j = 0; j < i; ++j) {
            TbRect_t b = layout->panes[j];
            if (b.w == 0 || b.h == 0) { continue; }
            CHECK(r.x >= b.x + b.w || b.x >= r.x + r.w ||
                  r.y >= b.y + b.h || b.y >= r.y + r.h);
        }
    }
    CHECK(live == layout->count && live >= 6 && live <= TB_MAX_PANES);
    bool ordered[TB_MAX_PANES] = {false};
    for (int i = 0; i < live; ++i) {
        CHECK(layout->order[i] >= 0 && layout->order[i] < TB_MAX_PANES);
        CHECK(panes[layout->order[i]] && !ordered[layout->order[i]]);
        ordered[layout->order[i]] = true;
    }
    CHECK(visible == (area.w <= 0 || area.h <= 0 ? 0 : layout->tiled ? live : 1));
    if (!layout->tiled) { CHECK(layout->divider_count == 0); return; }
    CHECK(layout->divider_count == live - 3);
    /* Only the two global column gutters intersect the global row gutter. */
    int gutters = -2;
    for (int i = 0; i < layout->divider_count; ++i) {
        TbRect_t r = layout->dividers[i].rect;
        CHECK(r.x >= area.x && r.y >= area.y && r.x + r.w <= area.x + area.w && r.y + r.h <= area.y + area.h);
        gutters += r.w * r.h;
        CHECK(tb_layout_divider_at(layout, r.x, r.y) >= 0);
    }
    CHECK(surface + gutters == area.w * area.h);
}

static uint32_t random_value(uint32_t *state)
{
    *state = *state * UINT32_C(1664525) + UINT32_C(1013904223);
    return *state;
}

static void independent_columns(void)
{
    TbLayout_t layout;
    tb_layout_init(&layout); layout.overlays = true;
    TbRect_t area = {1, 4, 138, 38};
    CHECK(tb_layout_arrange(&layout, area, 0));
    TbRect_t upper[3]; memcpy(upper, layout.panes, sizeof upper);
    for (int i = 0; i < 3; ++i) {
        CHECK(layout.panes[i + 3].h == 0 && !layout.lower_open[i]);
        CHECK(layout.panes[i].h == area.h - 2);
    }
    layout.lower_open[1] = true; layout.lower_height[1] = 9;
    CHECK(tb_layout_arrange(&layout, area, 4));
    CHECK(memcmp(&upper[0], &layout.panes[0], sizeof upper[0]) == 0);
    CHECK(memcmp(&upper[2], &layout.panes[2], sizeof upper[2]) == 0);
    CHECK(layout.panes[4].h == 9);
    CHECK(layout.panes[1].y + layout.panes[1].h + 1 == layout.panes[4].y);
    layout.lower_open[0] = layout.lower_open[2] = true;
    layout.lower_height[0] = 12; layout.lower_height[2] = 7;
    CHECK(tb_layout_arrange(&layout, area, 3));
    CHECK(layout.panes[3].h == 12 && layout.panes[4].h == 9 && layout.panes[5].h == 7);
    TbRect_t other[2] = {layout.panes[1], layout.panes[4]};
    int divider = tb_layout_divider_at(&layout, layout.panes[3].x, layout.panes[3].y - 1);
    CHECK(divider >= 0 && layout.dividers[divider].node == -4);
    CHECK(tb_layout_move_divider(&layout, divider, layout.panes[3].y - 4));
    CHECK(tb_layout_arrange(&layout, area, 3));
    CHECK(layout.panes[3].h == 15);
    CHECK(memcmp(&other[0], &layout.panes[1], sizeof other[0]) == 0);
    CHECK(memcmp(&other[1], &layout.panes[4], sizeof other[1]) == 0);
    int child = tb_layout_split(&layout, 3, TB_SPLIT_BELOW);
    CHECK(child >= 6 && tb_layout_root(&layout, child) == 3);
    for (int height = 9; height <= 50; ++height) {
        for (int width = 78; width <= 178; width += 10) {
            for (int focus = 0; focus < 6; ++focus) {
                (void)tb_layout_arrange(&layout, (TbRect_t){1, 4, width, height}, focus);
                CHECK(layout.lower_height[0] == 0); /* Significant cumulative height reset. */
                for (int i = 0; i < TB_MAX_PANES; ++i) {
                    TbRect_t r = layout.panes[i];
                    if (!r.w) { continue; }
                    CHECK(r.w >= 20 && r.h >= 7);
                    CHECK(r.x >= 1 && r.y >= 4 && r.x + r.w <= width + 1 && r.y + r.h <= height + 4);
                    CHECK(tb_layout_pane_at(&layout, r.x, r.y) == i);
                    for (int j = 0; j < i; ++j) {
                        TbRect_t q = layout.panes[j];
                        CHECK(!q.w || r.x >= q.x + q.w || q.x >= r.x + r.w ||
                              r.y >= q.y + q.h || q.y >= r.y + r.h);
                    }
                }
            }
        }
    }
    CHECK(tb_layout_arrange(&layout, area, child));
    CHECK(layout.panes[3].h >= 7 && layout.panes[child].h >= 7);
    layout.lower_open[0] = false;
    CHECK(tb_layout_arrange(&layout, area, 0));
    CHECK(layout.panes[3].h == 0 && layout.panes[child].h == 0);
    CHECK(memcmp(&upper[0], &layout.panes[0], sizeof upper[0]) == 0);
    /* Extreme divider requests leave both trees usable and preserve their IDs. */
    divider = tb_layout_divider_at(&layout, layout.panes[4].x, layout.panes[4].y - 1);
    CHECK(tb_layout_move_divider(&layout, divider, -999));
    CHECK(tb_layout_arrange(&layout, area, 4));
    CHECK(layout.panes[1].h == 7);
    CHECK(tb_layout_move_divider(&layout, tb_layout_divider_at(&layout, layout.panes[4].x, layout.panes[4].y - 1), 999));
    CHECK(tb_layout_arrange(&layout, area, 4));
    CHECK(layout.panes[4].h == 7);
    /* Reopening a retained wider lower tree must not steal another column's width. */
    tb_layout_init(&layout); layout.overlays = true; layout.lower_open[0] = true;
    CHECK(tb_layout_arrange(&layout, area, 3));
    child = tb_layout_split(&layout, 3, TB_SPLIT_RIGHT); CHECK(child >= 6);
    layout.lower_open[0] = false;
    CHECK(tb_layout_arrange(&layout, area, 0));
    divider = tb_layout_divider_at(&layout, layout.panes[0].x + layout.panes[0].w, area.y);
    CHECK(tb_layout_move_divider(&layout, divider, area.x + 30));
    CHECK(tb_layout_arrange(&layout, area, 0));
    int widths[3]; memcpy(widths, layout.widths, sizeof widths);
    layout.lower_open[0] = true;
    CHECK(tb_layout_arrange(&layout, area, child));
    CHECK(memcmp(widths, layout.widths, sizeof widths) == 0);
    CHECK(tb_layout_has_pane(&layout, 3) && layout.panes[child].w == widths[0]);
}

static void responsive_columns(void)
{
    TbLayout_t layout;
    tb_layout_init(&layout);
    layout.overlays = true;

    /* Exact automatic transition boundaries include both one-cell gutters. */
    for (int width = 84; width <= 128; ++width) {
        (void)tb_layout_arrange(&layout, (TbRect_t) {1, 4, width, 30}, 0);
        CHECK(layout.visible_count == (width < 85 ? 1 : width < 128 ? 2 : 3));
        for (int column = 0; column < 3; ++column)
            CHECK(!layout.widths[column] || layout.widths[column] >= 42);
    }

    const int widths[] = {80, 100, 140};
    for (int pass = 0; pass < 3; ++pass) {
        for (int size = 0; size < 3; ++size) {
            for (int height = 9; height <= 38; height += 29) {
                for (int focus = 0; focus < 6; ++focus) {
                    int selected = focus % 3;
                    for (int i = 0; i < 3; ++i)
                        layout.lower_open[i] = false;
                    (void)tb_layout_arrange(&layout, (TbRect_t) {1, 4, widths[size], height}, focus);
                    CHECK(layout.visible_count == size + 1);
                    int total = 0;
                    for (int column = 0; column < 3; ++column) {
                        bool visible = layout.widths[column] > 0;
                        CHECK((layout.panes[column].w > 0) == visible);
                        CHECK((layout.lower_bars[column].w > 0) == visible);
                        CHECK(!layout.panes[column + 3].w);
                        if (visible) {
                            CHECK(layout.widths[column] >= 42);
                            total += layout.widths[column];
                        }
                    }
                    CHECK(layout.widths[selected] > 0 && total + size == widths[size]);
                    layout.lower_open[selected] = true;
                    (void)tb_layout_arrange(&layout, layout.area, selected + 3);
                    CHECK(layout.panes[selected + 3].w == layout.widths[selected]);
                    CHECK(!layout.lower_bars[selected].w);
                    CHECK((layout.panes[selected].h > 0) == (height >= 15));
                }
            }
        }
    }

    tb_layout_init(&layout);
    layout.overlays = true;
    (void)tb_layout_arrange(&layout, (TbRect_t) {1, 4, 100, 30}, 2);
    CHECK(layout.visible_count == 2 && layout.visible_columns[0] == 1);
    int first_width = layout.panes[1].w;
    int hidden_weight = layout.columns[0];
    int pair_divider = tb_layout_divider_at(&layout, layout.panes[1].x + first_width, 4);
    CHECK(tb_layout_move_divider(&layout, pair_divider, layout.panes[1].x + first_width + 3));
    (void)tb_layout_arrange(&layout, layout.area, 2);
    CHECK(layout.panes[1].w == first_width + 3 && layout.columns[0] == hidden_weight);
    (void)tb_layout_arrange(&layout, layout.area, 1);
    CHECK(layout.visible_columns[0] == 1 && layout.panes[1].w == first_width + 3);

    tb_layout_init(&layout);
    layout.overlays = true;
    TbRect_t area = {1, 4, 200, 50};
    CHECK(tb_layout_arrange(&layout, area, 0));
    int divider = tb_layout_divider_at(&layout, layout.panes[0].x + layout.panes[0].w, area.y);
    CHECK(tb_layout_move_divider(&layout, divider, area.x + 100));
    int ratio = layout.columns[0];
    for (int width = 199; width > 150; --width) {
        area.w = width;
        CHECK(tb_layout_arrange(&layout, area, 0));
        CHECK(layout.columns[0] == ratio);
    }
    area.w = 150;
    CHECK(tb_layout_arrange(&layout, area, 0));
    CHECK(!layout.width_adjusted && layout.columns[0] == 3333);
    CHECK(layout.widths[2] - layout.widths[0] <= 1);
    divider = tb_layout_divider_at(&layout, layout.panes[0].x + layout.panes[0].w, area.y);
    CHECK(tb_layout_move_divider(&layout, divider, area.x + 55));
    ratio = layout.columns[0];
    for (int repeat = 0; repeat < 10; ++repeat) {
        CHECK(tb_layout_arrange(&layout, area, 0));
        CHECK(layout.columns[0] == ratio);
    }
    area.w = 145;
    layout.lower_open[0] = true;
    CHECK(tb_layout_arrange(&layout, area, 3));
    divider = tb_layout_divider_at(&layout, layout.panes[3].x, layout.panes[3].y - 1);
    CHECK(tb_layout_move_divider(&layout, divider, area.y + 39));
    CHECK(layout.lower_height[0] == 10);
    area.h = 40;
    CHECK(tb_layout_arrange(&layout, area, 3));
    CHECK(layout.lower_height[0] == 10 && layout.columns[0] == ratio);
    area.h = 37;
    CHECK(tb_layout_arrange(&layout, area, 3));
    CHECK(!layout.height_adjusted && !layout.lower_height[0]);
    CHECK(layout.panes[0].h == layout.panes[3].h && layout.columns[0] == ratio);
}


int main(void)
{
    responsive_columns();
    independent_columns();
    TbLayout_t layout;
    tb_layout_init(&layout);
    CHECK(tb_layout_arrange(&layout, (TbRect_t){1, 4, 138, 38}, 0));
    invariants(&layout, 0);
    CHECK(layout.panes[0].w == 48 && layout.panes[1].w == 46);
    CHECK(layout.panes[0].h > layout.panes[3].h);
    TbRect_t original = layout.panes[0];
    int added = tb_layout_split(&layout, 0, TB_SPLIT_RIGHT);
    CHECK(added == 6 && layout.count == 7);
    invariants(&layout, added);
    CHECK(tb_layout_close(&layout, added) == 0);
    CHECK(memcmp(&original, &layout.panes[0], sizeof original) == 0);
    CHECK(tb_layout_close(&layout, 0) == -1);
    CHECK(tb_layout_split(&layout, 0, TB_SPLIT_BELOW) == 6);
    CHECK(tb_layout_close(&layout, 0) == 6); /* original leaf may close inside a split */
    CHECK(!tb_layout_has_pane(&layout, 0) && tb_layout_has_pane(&layout, 6));
    invariants(&layout, 6);

    /* Shrink/restore preserves tree structure, ratios, order and all pane IDs. */
    TbLayout_t before = layout;
    for (int height = 0; height < 64; ++height) {
        for (int width = 0; width < 200; ++width) {
            for (int i = 0; i < layout.count; ++i) {
                int focus = layout.order[i];
                (void)tb_layout_arrange(&layout, (TbRect_t){2, 3, width, height}, focus);
                invariants(&layout, focus);
                CHECK(memcmp(before.nodes, layout.nodes, sizeof before.nodes) == 0);
            }
        }
    }
    tb_layout_init(&layout);
    CHECK(!tb_layout_has_pane(&layout, -1) && !tb_layout_has_pane(&layout, TB_MAX_PANES));
    CHECK(!tb_rect_contains((TbRect_t){0}, 0, 0));
    CHECK(tb_rect_contains((TbRect_t){2, 3, 4, 5}, 2, 3));
    CHECK(!tb_rect_contains((TbRect_t){2, 3, 4, 5}, 6, 3));
    CHECK(!tb_rect_contains((TbRect_t){2, 3, 4, 5}, 2, 8));
    uint32_t state = UINT32_C(0xB066E2);
    int focus = 0;
    for (int iteration = 0; iteration < 12000; ++iteration) {
        unsigned action = random_value(&state) % 5;
        int width = 100 + (int)(random_value(&state) % 1900);
        int height = 20 + (int)(random_value(&state) % 180);
        (void)tb_layout_arrange(&layout, (TbRect_t){1, 2, width, height}, focus);
        int pane = layout.order[random_value(&state) % (unsigned)layout.count];
        if (action < 2) {
            before = layout;
            int next = tb_layout_split(&layout, pane, action == 0 ? TB_SPLIT_RIGHT : TB_SPLIT_BELOW);
            if (next < 0) { CHECK(memcmp(&before, &layout, sizeof layout) == 0); }
            else { focus = next; }
        } else if (action == 2) {
            int next = tb_layout_close(&layout, pane);
            if (next >= 0) { focus = next; }
        } else if (action == 3 && layout.divider_count > 0) {
            int divider = (int)(random_value(&state) % (unsigned)layout.divider_count);
            int position = (int)(random_value(&state) % 3000) - 500;
            CHECK(tb_layout_move_divider(&layout, divider, position));
        } else { focus = pane; }
        (void)tb_layout_arrange(&layout, layout.area, focus);
        invariants(&layout, focus);
    }
    /* Fill the pool, reject overflow, then reuse freed slots repeatedly. */
    tb_layout_init(&layout);
    for (int cycle = 0; cycle < 3; ++cycle) {
        while (layout.count < TB_MAX_PANES) {
            CHECK(tb_layout_arrange(&layout, (TbRect_t){0, 0, 6000, 1000}, 0));
            int pane = layout.order[0];
            for (int i = 1; i < layout.count; ++i) {
                int candidate = layout.order[i];
                if (layout.panes[candidate].h > layout.panes[pane].h) { pane = candidate; }
            }
            CHECK(tb_layout_split(&layout, pane, TB_SPLIT_BELOW) >= 0);
        }
        before = layout;
        CHECK(tb_layout_split(&layout, 0, TB_SPLIT_RIGHT) == -1);
        CHECK(memcmp(&before, &layout, sizeof layout) == 0);
        while (layout.count > 6) {
            int pane = TB_MAX_PANES - 1;
            while (!tb_layout_has_pane(&layout, pane)) { --pane; }
            CHECK(tb_layout_close(&layout, pane) >= 0);
        }
    }
    puts("PASS layout tree, split/collapse, resize bounds, hit tests, pool reuse and 12000 deterministic operations");
    return EXIT_SUCCESS;
}
