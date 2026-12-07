cmake_minimum_required(VERSION 3.22.1)
project(florida_native LANGUAGES CXX)

add_library(florida_native SHARED
    native-lib.cpp
    android_game_data.cpp
    game_state.cpp
    touch_controller.cpp
    hud_layout.cpp
    hud_renderer.cpp
    img_archive.cpp
    rw_chunk_reader.cpp
    rw_inspector.cpp
    dff_decoder.cpp
    dff_mesh_builder.cpp
    material_resolver.cpp
    gles_mesh.cpp
    gles_texture.cpp
    gles_model.cpp
    gles_model_cache.cpp
    world_scene_renderer.cpp
    txd_decoder.cpp
    col_decoder.cpp
    world_database.cpp
    world_streamer.cpp
    world_asset_resolver.cpp
    asset_catalog.cpp
    archive_store.cpp
    model_asset_loader.cpp
    model_cache.cpp
)

target_compile_features(florida_native PRIVATE cxx_std_20)
target_compile_options(florida_native PRIVATE -Wall -Wextra -Wpedantic)

find_library(log-lib log)
find_library(android-lib android)
find_library(gles-lib GLESv3)

target_link_libraries(florida_native
    ${gles-lib}
    ${android-lib}
    ${log-lib}
)
