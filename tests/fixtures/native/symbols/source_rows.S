/* Exact physical line rows for the managed-set boundary. This linked artifact
 * is decoded offline; its entry point is never executed. Explicit DWARF avoids
 * compiler-dependent duplicate-row elimination and statement placement. */
.file 1 "source_rows.S"
.text
.globl native_source_256
.type native_source_256, @function
native_source_256:
.rept 256
.loc 1 100 0 is_stmt 1
.byte 0x90
.endr
.loc 1 101 0 is_stmt 1
.byte 0xc3
.Lend256:
.size native_source_256, .Lend256 - native_source_256

.globl native_source_257
.type native_source_257, @function
native_source_257:
.rept 257
.loc 1 200 0 is_stmt 1
.byte 0x90
.endr
.loc 1 201 0 is_stmt 1
.byte 0xc3
.Lend257:
.size native_source_257, .Lend257 - native_source_257

.section .debug_abbrev,"",@progbits
.uleb128 1
.uleb128 0x11 /* DW_TAG_compile_unit */
.byte 1
.uleb128 0x10 /* DW_AT_stmt_list */
.uleb128 0x17 /* DW_FORM_sec_offset */
.uleb128 0x03 /* DW_AT_name */
.uleb128 0x08 /* DW_FORM_string */
.uleb128 0x1b /* DW_AT_comp_dir */
.uleb128 0x08
.uleb128 0x13 /* DW_AT_language */
.uleb128 0x05 /* DW_FORM_data2 */
.byte 0, 0
.uleb128 2
.uleb128 0x2e /* DW_TAG_subprogram */
.byte 0
.uleb128 0x03
.uleb128 0x08
.uleb128 0x3a /* DW_AT_decl_file */
.uleb128 0x0b /* DW_FORM_data1 */
.uleb128 0x3b /* DW_AT_decl_line */
.uleb128 0x06 /* DW_FORM_data4 */
.uleb128 0x11 /* DW_AT_low_pc */
.uleb128 0x01 /* DW_FORM_addr */
.uleb128 0x12 /* DW_AT_high_pc */
.uleb128 0x06
.uleb128 0x3f /* DW_AT_external */
.uleb128 0x19 /* DW_FORM_flag_present */
.byte 0, 0, 0

.section .debug_info,"",@progbits
.long .Lunit_end - .Lunit_begin
.Lunit_begin:
.short 4
.long 0
.byte 8
.uleb128 1
.long 0
.asciz "source_rows.S"
.asciz "."
.short 0x1d /* DW_LANG_C11 */
.uleb128 2
.asciz "native_source_256"
.byte 1
.long 100
.quad native_source_256
.long .Lend256 - native_source_256
.uleb128 2
.asciz "native_source_257"
.byte 1
.long 200
.quad native_source_257
.long .Lend257 - native_source_257
.byte 0
.Lunit_end:

.section .note.GNU-stack,"",@progbits
