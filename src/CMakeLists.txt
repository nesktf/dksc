set(MESA_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/mesa-imported")
set(UAM_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/uam")

set(UAM_MESA_C_SOURCES
  "${MESA_SRC_DIR}/compiler/blob.c"
  "${MESA_SRC_DIR}/compiler/shader_enums.c"
  "${MESA_SRC_DIR}/main/imports.c"
  "${MESA_SRC_DIR}/main/shaderimage.c"
  "${MESA_SRC_DIR}/main/uniforms.c"
  "${MESA_SRC_DIR}/program/prog_instruction.c"
  "${MESA_SRC_DIR}/program/prog_parameter.c"
  "${MESA_SRC_DIR}/program/symbol_table.c"
  "${MESA_SRC_DIR}/state_tracker/st_format.c"
  "${MESA_SRC_DIR}/tgsi/tgsi_aa_point.c"
  "${MESA_SRC_DIR}/tgsi/tgsi_build.c"
  "${MESA_SRC_DIR}/tgsi/tgsi_dump.c"
  "${MESA_SRC_DIR}/tgsi/tgsi_emulate.c"
  "${MESA_SRC_DIR}/tgsi/tgsi_from_mesa.c"
  "${MESA_SRC_DIR}/tgsi/tgsi_info.c"
  "${MESA_SRC_DIR}/tgsi/tgsi_iterate.c"
  "${MESA_SRC_DIR}/tgsi/tgsi_lowering.c"
  "${MESA_SRC_DIR}/tgsi/tgsi_parse.c"
  "${MESA_SRC_DIR}/tgsi/tgsi_point_sprite.c"
  "${MESA_SRC_DIR}/tgsi/tgsi_sanity.c"
  "${MESA_SRC_DIR}/tgsi/tgsi_scan.c"
  "${MESA_SRC_DIR}/tgsi/tgsi_strings.c"
  "${MESA_SRC_DIR}/tgsi/tgsi_text.c"
  "${MESA_SRC_DIR}/tgsi/tgsi_transform.c"
  "${MESA_SRC_DIR}/tgsi/tgsi_two_side.c"
  "${MESA_SRC_DIR}/tgsi/tgsi_ureg.c"
  "${MESA_SRC_DIR}/tgsi/tgsi_util.c"
  "${MESA_SRC_DIR}/util/bitscan.c"
  "${MESA_SRC_DIR}/util/half_float.c"
  "${MESA_SRC_DIR}/util/hash_table.c"
  "${MESA_SRC_DIR}/util/ralloc.c"
  "${MESA_SRC_DIR}/util/set.c"
  "${MESA_SRC_DIR}/util/string_buffer.c"
  "${MESA_SRC_DIR}/util/strtod.c"
  "${MESA_SRC_DIR}/util/u_bitmask.c"
  "${MESA_SRC_DIR}/util/u_debug.c"
  "${MESA_SRC_DIR}/util/u_format.c"
  "${MESA_SRC_DIR}/cso_cache/cso_cache.c"
  "${MESA_SRC_DIR}/cso_cache/cso_hash.c"
  "${MESA_SRC_DIR}/glsl/glcpp/glcpp-parse.c"
  "${MESA_SRC_DIR}/glsl/glcpp/glcpp-lex.c"
  "${MESA_SRC_DIR}/glsl/glcpp/pp.c"
  "${UAM_SRC_DIR}/mini-os.c"
)

set(UAM_MESA_CXX_SOURCES
  "${MESA_SRC_DIR}/codegen/nv50_ir.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_bb.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_build_util.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_emit_gk110.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_emit_gm107.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_emit_nv50.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_emit_nvc0.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_from_tgsi.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_graph.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_lowering_gm107.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_lowering_nv50.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_lowering_nvc0.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_peephole.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_print.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_ra.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_ssa.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_target.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_target_gm107.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_target_nv50.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_target_nvc0.cpp"
  "${MESA_SRC_DIR}/codegen/nv50_ir_util.cpp"
  "${MESA_SRC_DIR}/compiler/glsl_types.cpp"
  "${MESA_SRC_DIR}/glsl/glsl_parser.cpp"
  "${MESA_SRC_DIR}/glsl/glsl_lexer.cpp"
  "${MESA_SRC_DIR}/glsl/ast_array_index.cpp"
  "${MESA_SRC_DIR}/glsl/ast_expr.cpp"
  "${MESA_SRC_DIR}/glsl/ast_function.cpp"
  "${MESA_SRC_DIR}/glsl/ast_to_hir.cpp"
  "${MESA_SRC_DIR}/glsl/ast_type.cpp"
  "${MESA_SRC_DIR}/glsl/builtin_functions.cpp"
  "${MESA_SRC_DIR}/glsl/builtin_types.cpp"
  "${MESA_SRC_DIR}/glsl/builtin_variables.cpp"
  "${MESA_SRC_DIR}/glsl/generate_ir.cpp"
  "${MESA_SRC_DIR}/glsl/glsl_parser_extras.cpp"
  "${MESA_SRC_DIR}/glsl/glsl_symbol_table.cpp"
  "${MESA_SRC_DIR}/glsl/hir_field_selection.cpp"
  "${MESA_SRC_DIR}/glsl/ir.cpp"
  "${MESA_SRC_DIR}/glsl/ir_array_refcount.cpp"
  "${MESA_SRC_DIR}/glsl/ir_basic_block.cpp"
  "${MESA_SRC_DIR}/glsl/ir_builder.cpp"
  "${MESA_SRC_DIR}/glsl/ir_clone.cpp"
  "${MESA_SRC_DIR}/glsl/ir_constant_expression.cpp"
  "${MESA_SRC_DIR}/glsl/ir_equals.cpp"
  "${MESA_SRC_DIR}/glsl/ir_expression_flattening.cpp"
  "${MESA_SRC_DIR}/glsl/ir_function.cpp"
  "${MESA_SRC_DIR}/glsl/ir_function_can_inline.cpp"
  "${MESA_SRC_DIR}/glsl/ir_function_detect_recursion.cpp"
  "${MESA_SRC_DIR}/glsl/ir_hierarchical_visitor.cpp"
  "${MESA_SRC_DIR}/glsl/ir_hv_accept.cpp"
  "${MESA_SRC_DIR}/glsl/ir_print_visitor.cpp"
  "${MESA_SRC_DIR}/glsl/ir_reader.cpp"
  "${MESA_SRC_DIR}/glsl/ir_rvalue_visitor.cpp"
  "${MESA_SRC_DIR}/glsl/ir_set_program_inouts.cpp"
  "${MESA_SRC_DIR}/glsl/ir_validate.cpp"
  "${MESA_SRC_DIR}/glsl/ir_variable_refcount.cpp"
  "${MESA_SRC_DIR}/glsl/link_atomics.cpp"
  "${MESA_SRC_DIR}/glsl/link_functions.cpp"
  "${MESA_SRC_DIR}/glsl/link_interface_blocks.cpp"
  "${MESA_SRC_DIR}/glsl/link_uniform_block_active_visitor.cpp"
  "${MESA_SRC_DIR}/glsl/link_uniform_blocks.cpp"
  "${MESA_SRC_DIR}/glsl/link_uniform_initializers.cpp"
  "${MESA_SRC_DIR}/glsl/link_uniforms.cpp"
  "${MESA_SRC_DIR}/glsl/link_varyings.cpp"
  "${MESA_SRC_DIR}/glsl/linker.cpp"
  "${MESA_SRC_DIR}/glsl/linker_util.cpp"
  "${MESA_SRC_DIR}/glsl/loop_analysis.cpp"
  "${MESA_SRC_DIR}/glsl/loop_unroll.cpp"
  "${MESA_SRC_DIR}/glsl/lower_blend_equation_advanced.cpp"
  "${MESA_SRC_DIR}/glsl/lower_buffer_access.cpp"
  "${MESA_SRC_DIR}/glsl/lower_const_arrays_to_uniforms.cpp"
  "${MESA_SRC_DIR}/glsl/lower_cs_derived.cpp"
  "${MESA_SRC_DIR}/glsl/lower_discard.cpp"
  "${MESA_SRC_DIR}/glsl/lower_discard_flow.cpp"
  "${MESA_SRC_DIR}/glsl/lower_distance.cpp"
  "${MESA_SRC_DIR}/glsl/lower_if_to_cond_assign.cpp"
  "${MESA_SRC_DIR}/glsl/lower_instructions.cpp"
  "${MESA_SRC_DIR}/glsl/lower_int64.cpp"
  "${MESA_SRC_DIR}/glsl/lower_jumps.cpp"
  "${MESA_SRC_DIR}/glsl/lower_mat_op_to_vec.cpp"
  "${MESA_SRC_DIR}/glsl/lower_named_interface_blocks.cpp"
  "${MESA_SRC_DIR}/glsl/lower_noise.cpp"
  "${MESA_SRC_DIR}/glsl/lower_offset_array.cpp"
  "${MESA_SRC_DIR}/glsl/lower_output_reads.cpp"
  "${MESA_SRC_DIR}/glsl/lower_packed_varyings.cpp"
  "${MESA_SRC_DIR}/glsl/lower_packing_builtins.cpp"
  "${MESA_SRC_DIR}/glsl/lower_shared_reference.cpp"
  "${MESA_SRC_DIR}/glsl/lower_subroutine.cpp"
  "${MESA_SRC_DIR}/glsl/lower_tess_level.cpp"
  "${MESA_SRC_DIR}/glsl/lower_texture_projection.cpp"
  "${MESA_SRC_DIR}/glsl/lower_ubo_reference.cpp"
  "${MESA_SRC_DIR}/glsl/lower_variable_index_to_cond_assign.cpp"
  "${MESA_SRC_DIR}/glsl/lower_vec_index_to_cond_assign.cpp"
  "${MESA_SRC_DIR}/glsl/lower_vec_index_to_swizzle.cpp"
  "${MESA_SRC_DIR}/glsl/lower_vector.cpp"
  "${MESA_SRC_DIR}/glsl/lower_vector_derefs.cpp"
  "${MESA_SRC_DIR}/glsl/lower_vector_insert.cpp"
  "${MESA_SRC_DIR}/glsl/lower_vertex_id.cpp"
  "${MESA_SRC_DIR}/glsl/opt_algebraic.cpp"
  "${MESA_SRC_DIR}/glsl/opt_array_splitting.cpp"
  "${MESA_SRC_DIR}/glsl/opt_conditional_discard.cpp"
  "${MESA_SRC_DIR}/glsl/opt_constant_folding.cpp"
  "${MESA_SRC_DIR}/glsl/opt_constant_propagation.cpp"
  "${MESA_SRC_DIR}/glsl/opt_constant_variable.cpp"
  "${MESA_SRC_DIR}/glsl/opt_copy_propagation_elements.cpp"
  "${MESA_SRC_DIR}/glsl/opt_dead_builtin_variables.cpp"
  "${MESA_SRC_DIR}/glsl/opt_dead_builtin_varyings.cpp"
  "${MESA_SRC_DIR}/glsl/opt_dead_code.cpp"
  "${MESA_SRC_DIR}/glsl/opt_dead_code_local.cpp"
  "${MESA_SRC_DIR}/glsl/opt_dead_functions.cpp"
  "${MESA_SRC_DIR}/glsl/opt_flatten_nested_if_blocks.cpp"
  "${MESA_SRC_DIR}/glsl/opt_flip_matrices.cpp"
  "${MESA_SRC_DIR}/glsl/opt_function_inlining.cpp"
  "${MESA_SRC_DIR}/glsl/opt_if_simplification.cpp"
  "${MESA_SRC_DIR}/glsl/opt_minmax.cpp"
  "${MESA_SRC_DIR}/glsl/opt_rebalance_tree.cpp"
  "${MESA_SRC_DIR}/glsl/opt_redundant_jumps.cpp"
  "${MESA_SRC_DIR}/glsl/opt_structure_splitting.cpp"
  "${MESA_SRC_DIR}/glsl/opt_swizzle.cpp"
  "${MESA_SRC_DIR}/glsl/opt_tree_grafting.cpp"
  "${MESA_SRC_DIR}/glsl/opt_vectorize.cpp"
  "${MESA_SRC_DIR}/glsl/propagate_invariance.cpp"
  "${MESA_SRC_DIR}/glsl/s_expression.cpp"
  "${MESA_SRC_DIR}/glsl/serialize.cpp"
  "${MESA_SRC_DIR}/glsl/standalone_scaffolding.cpp"
  "${MESA_SRC_DIR}/glsl/string_to_uint_map.cpp"
  "${MESA_SRC_DIR}/main/uniform_query.cpp"
  "${MESA_SRC_DIR}/program/ir_to_mesa.cpp"
  "${MESA_SRC_DIR}/state_tracker/st_glsl_to_tgsi.cpp"
  "${MESA_SRC_DIR}/state_tracker/st_glsl_to_tgsi_array_merge.cpp"
  "${MESA_SRC_DIR}/state_tracker/st_glsl_to_tgsi_private.cpp"
  "${MESA_SRC_DIR}/state_tracker/st_glsl_to_tgsi_temprename.cpp"
  "${MESA_SRC_DIR}/state_tracker/st_glsl_types.cpp"
  "${UAM_SRC_DIR}/compiler_iface.cpp"
  "${UAM_SRC_DIR}/glsl_frontend.cpp"
  "${UAM_SRC_DIR}/tgsi_support.cpp"
)

include(CheckSymbolExists)
set(CMAKE_REQUIRED_DEFINITIONS "-D_GNU_SOURCE")
check_symbol_exists(posix_memalign "stdlib.h" UAM_HAVE_POSIX_MEMALIGN)
unset(CMAKE_REQUIRED_DEFINITIONS)

set(UAM_COMPILE_DEFINITIONS DESKTOP _USE_MATH_DEFINES NDEBUG)
if(NOT WIN32)
  list(APPEND UAM_COMPILE_DEFINITIONS _GNU_SOURCE)
endif()
if(UAM_HAVE_POSIX_MEMALIGN)
  list(APPEND UAM_COMPILE_DEFINITIONS HAVE_POSIX_MEMALIGN)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "NintendoSwitch")
  list(APPEND UAM_COMPILE_DEFINITIONS HAVE_SWITCH_PLATFORM)
endif()
if(MINGW)
  list(APPEND UAM_COMPILE_DEFINITIONS __STDC_FORMAT_MACROS __USE_MINGW_ANSI_STDIO=1)
endif()

set(UAM_INCLUDE_DIRS
  "${MESA_SRC_DIR}"
  "${UAM_SRC_DIR}"
)

function(uam_configure_target target)
  target_include_directories(${target} PRIVATE ${UAM_INCLUDE_DIRS})
  target_compile_definitions(${target} PRIVATE ${UAM_COMPILE_DEFINITIONS})
  set_target_properties(${target} PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    C_VISIBILITY_PRESET hidden
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN YES
  )
  if(MINGW)
    target_compile_options(${target} PRIVATE -mno-ms-bitfields)
  endif()
endfunction()

add_library(uam_mesa_c OBJECT ${UAM_MESA_C_SOURCES})
uam_configure_target(uam_mesa_c)
set_target_properties(uam_mesa_c PROPERTIES
  C_STANDARD 99
  C_STANDARD_REQUIRED YES
  C_EXTENSIONS YES
)

add_library(uam_mesa_cxx OBJECT ${UAM_MESA_CXX_SOURCES})
uam_configure_target(uam_mesa_cxx)
set_target_properties(uam_mesa_cxx PROPERTIES
  CXX_STANDARD 11
  CXX_STANDARD_REQUIRED YES
  CXX_EXTENSIONS YES
)
