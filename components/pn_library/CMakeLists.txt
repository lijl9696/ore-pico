set(shelf_art_c ${CMAKE_CURRENT_BINARY_DIR}/pn_shelf_art.c)
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_custom_command(OUTPUT ${shelf_art_c} COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/../../tools/embed_shelf_art.py ${CMAKE_CURRENT_LIST_DIR}/../../assets/bookshelf/bindings.pn4 ${shelf_art_c} DEPENDS ${CMAKE_CURRENT_LIST_DIR}/../../tools/embed_shelf_art.py ${CMAKE_CURRENT_LIST_DIR}/../../tools/embed_binary.py ${CMAKE_CURRENT_LIST_DIR}/../../assets/bookshelf/bindings.pn4 VERBATIM)
    set_source_files_properties(${shelf_art_c} PROPERTIES GENERATED TRUE)
endif()
# 娱乐页已整体移除：不再编译八款游戏及其题库资源，节省应用分区空间。/ Entertainment has been removed entirely: the eight games and their puzzle banks are no longer built, reclaiming application flash.
idf_component_register(SRCS ${shelf_art_c} pn_catalog_index.c pn_catalog.c pn_cover.c pn_opening_view.c pn_shelf_view.c pn_stats_view.c pn_excerpts_ui.c pn_search_ui.c pn_book_actions.c pn_file_manager.c pn_font_preview.c pn_menu_cache.c INCLUDE_DIRS include REQUIRES pn_storage pn_text pn_font pn_ui pn_format pn_image pn_widgets pn_zlib)
