# Create a static library
qt_add_library(range-model-lib
    STATIC
        src/rml_acoustic_setup.cpp
        src/rml_boundary_condition.cpp
        src/rml_condition.cpp
        src/rml_condition_component.cpp
        src/rml_cut.cpp
        src/rml_capability_registry.cpp
        src/rml_dof.cpp
        src/rml_eigen_value_solver_conf.cpp
        src/rml_element.cpp
        src/rml_element_descriptor.cpp
        src/rml_element_capability.cpp
        src/rml_element_group.cpp
        src/rml_element_shape_derivation.cpp
        src/rml_element_shape_function.cpp
        src/rml_entity_group.cpp
        src/rml_entity_group_data.cpp
        src/rml_environment_condition.cpp
        src/rml_file.cpp
        src/rml_file_header.cpp
        src/rml_file_io.cpp
        src/rml_file_utils.cpp
        src/rml_gl_display_properties.cpp
        src/rml_gl_light.cpp
        src/rml_initial_condition.cpp
        src/rml_interpolated_element.cpp
        src/rml_interpolated_entity.cpp
        src/rml_interpolated_node.cpp
        src/rml_iso.cpp
        src/rml_line.cpp
        src/rml_material.cpp
        src/rml_material_evaluation.cpp
        src/rml_material_property.cpp
        src/rml_matrix_solver_conf.cpp
        src/rml_mesh_generator.cpp
        src/rml_gmsh_mesh_backend.cpp
        src/rml_mesh_input.cpp
        src/rml_mesh_quality.cpp
        src/rml_mesh_setup.cpp
        src/rml_modal_setup.cpp
        src/rml_parallel_execution_config.cpp
        src/rml_model.cpp
        src/rml_model_data.cpp
        src/rml_model_msh.cpp
        src/rml_model_raw.cpp
        src/rml_model_stl.cpp
        src/rml_monitoring_point.cpp
        src/rml_monitoring_point_manager.cpp
        src/rml_node.cpp
        src/rml_patch.cpp
        src/rml_patch_book.cpp
        src/rml_patch_input.cpp
        src/rml_point.cpp
        src/rml_polygon.cpp
        src/rml_problem.cpp
        src/rml_problem_capability.cpp
        src/rml_problem_setup.cpp
        src/rml_problem_task_item.cpp
        src/rml_structural_product_profile.cpp
        src/rml_structural_interaction.cpp
        src/rml_structural_dynamics_setup.cpp
        src/rml_structural_static_continuation_setup.cpp
        src/rml_structural_cable_setup.cpp
        src/rml_structural_piezo_setup.cpp
        src/rml_structural_piezo_readout_setup.cpp
        src/rml_structural_piezo_layered_setup.cpp
        src/rml_structural_native_control.cpp
        src/rml_structural_truss_dynamics_setup.cpp
        src/rml_structural_truss_dynamics_restart_data.cpp
        src/rml_structural_thermal_control_setup.cpp
        src/rml_structural_control_setup.cpp
        src/rml_structural_dynamics_restart_data.cpp
        src/rml_radiation_setup.cpp
        src/rml_results.cpp
        src/rml_save_file.cpp
        src/rml_scalar_field.cpp
        src/rml_segment.cpp
        src/rml_shape_generator.cpp
        src/rml_sparse_matrix.cpp
        src/rml_stream_line.cpp
        src/rml_surface.cpp
        src/rml_tetgen.cpp
        src/rml_tetrahedron.cpp
        src/rml_time_solver.cpp
        src/rml_triangle.cpp
        src/rml_triangulate.cpp
        src/rml_variable.cpp
        src/rml_variable_data.cpp
        src/rml_vector_field.cpp
        src/rml_view_factor_matrix.cpp
        src/rml_view_factor_matrix_header.cpp
        src/rml_view_factor_row.cpp
        src/rml_volume.cpp

        include/rml_acoustic_setup.h
        include/rml_boundary_condition.h
        include/rml_condition.h
        include/rml_condition_component.h
        include/rml_cut.h
        include/rml_capability_registry.h
        include/rml_dof.h
        include/rml_eigen_value_solver_conf.h
        include/rml_element.h
        include/rml_element_descriptor.h
        include/rml_element_capability.h
        include/rml_element_group.h
        include/rml_element_shape_derivation.h
        include/rml_element_shape_function.h
        include/rml_entity_group.h
        include/rml_entity_group_data.h
        include/rml_environment_condition.h
        include/rml_file.h
        include/rml_file_header.h
        include/rml_file_io.h
        include/rml_file_utils.h
        include/rml_gl_display_properties.h
        include/rml_gl_light.h
        include/rml_initial_condition.h
        include/rml_interpolated_element.h
        include/rml_interpolated_entity.h
        include/rml_interpolated_node.h
        include/rml_iso.h
        include/rml_line.h
        include/rml_material.h
        include/rml_material_evaluation.h
        include/rml_material_property.h
        include/rml_matrix_solver_conf.h
        include/rml_mesh_generator.h
        include/rml_mesh_input.h
        include/rml_mesh_pipeline.h
        include/rml_mesh_setup.h
        include/rml_modal_setup.h
        include/rml_parallel_execution_config.h
        include/rml_model.h
        include/rml_model_data.h
        include/rml_model_msh.h
        include/rml_model_raw.h
        include/rml_model_stl.h
        include/rml_monitoring_point.h
        include/rml_monitoring_point_manager.h
        include/rml_node.h
        include/rml_patch.h
        include/rml_patch_book.h
        include/rml_patch_input.h
        include/rml_point.h
        include/rml_polygon.h
        include/rml_problem.h
        include/rml_problem_capability.h
        include/rml_problem_setup.h
        include/rml_problem_task_item.h
        include/rml_problem_type.h
        include/rml_structural_product_profile.h
        include/rml_structural_interaction.h
        include/rml_structural_dynamics_setup.h
        include/rml_structural_static_continuation_setup.h
        include/rml_structural_cable_setup.h
        include/rml_structural_piezo_setup.h
        include/rml_structural_piezo_readout_setup.h
        include/rml_structural_piezo_layered_setup.h
        include/rml_structural_native_control.h
        include/rml_structural_truss_dynamics_setup.h
        include/rml_structural_truss_dynamics_restart_data.h
        include/rml_structural_thermal_control_setup.h
        include/rml_structural_control_setup.h
        include/rml_structural_dynamics_restart_data.h
        include/rml_radiation_setup.h
        include/rml_results.h
        include/rml_save_file.h
        include/rml_scalar_field.h
        include/rml_segment.h
        include/rml_shape_generator.h
        include/rml_sparse_matrix.h
        include/rml_sparse_vector.h
        include/rml_stream_line.h
        include/rml_surface.h
        include/rml_tetgen.h
        include/rml_tetrahedron.h
        include/rml_time_solver.h
        include/rml_triangle.h
        include/rml_triangulate.h
        include/rml_variable.h
        include/rml_variable_data.h
        include/rml_display_range.h
        include/rml_vector_field.h
        include/rml_view_factor_matrix.h
        include/rml_view_factor_matrix_header.h
        include/rml_view_factor_row.h
        include/rml_volume.h
)

# Compiler definitions
target_sources(range-model-lib PRIVATE src/rml_structural_piezo_axial_setup.cpp include/rml_structural_piezo_axial_setup.h)
target_compile_definitions(range-model-lib
    PRIVATE
        FILE_MAJOR_VERSION=1
        FILE_MINOR_VERSION=3
        FILE_RELEASE_VERSION=16
        MODEL_FILE_RELEASE_VERSION=25
        TETLIBRARY
)

# Include directories
target_include_directories(range-model-lib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(range-model-lib
    PUBLIC
        range-base-lib
        TetGen
        OpenMP::OpenMP_CXX
        Qt6::Gui
        common_defines
)

# Optional mature 1D/2D/3D meshing backend. The public mesh contract remains
# independent of Gmsh and the existing TetGen volume path remains available.
set(RANGE_GMSH_ROOT "" CACHE PATH "Gmsh SDK root (contains include/gmsh.h and lib)")
if(RANGE_GMSH_ROOT)
    find_path(RANGE_GMSH_INCLUDE_DIR gmsh.h HINTS "${RANGE_GMSH_ROOT}/include" NO_DEFAULT_PATH REQUIRED)
    if(WIN32)
        find_library(RANGE_GMSH_LIBRARY NAMES gmsh.dll gmsh HINTS "${RANGE_GMSH_ROOT}/lib" NO_DEFAULT_PATH REQUIRED)
        find_file(RANGE_GMSH_RUNTIME NAMES gmsh-4.15.dll gmsh.dll HINTS "${RANGE_GMSH_ROOT}/lib" NO_DEFAULT_PATH REQUIRED)
    else()
        find_library(RANGE_GMSH_LIBRARY NAMES gmsh HINTS "${RANGE_GMSH_ROOT}/lib" REQUIRED)
    endif()
    target_include_directories(range-model-lib PRIVATE "${RANGE_GMSH_INCLUDE_DIR}")
    target_link_libraries(range-model-lib PUBLIC "${RANGE_GMSH_LIBRARY}")
    target_compile_definitions(range-model-lib PUBLIC RANGE_HAVE_GMSH)
    if(MSVC)
        # Official Windows SDK binaries use MinGW; the generated C++ ABI is
        # incompatible with MSVC. Gmsh ships a C-backed C++ wrapper expressly
        # for this case.
        target_compile_definitions(range-model-lib PRIVATE RANGE_GMSH_C_WRAPPER)
    endif()
endif()

# Unit tests (opt-in via -DRANGE_BUILD_TESTS=ON)
if(RANGE_BUILD_TESTS)
    add_subdirectory(tests)
endif()
