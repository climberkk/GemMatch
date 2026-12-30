# 只使用整合版随附的接口，避免旧分支缺少 FindGroups 或 RoundEvent::groups。
set(deps "${CMAKE_CURRENT_SOURCE_DIR}/team-sources")
foreach(source IN ITEMS A.cpp A.h final_pro.cpp final_pro.h
        StarGems/dialogs/Ranking.cpp StarGems/dialogs/Ranking.h StarGems/dialogs/rankdialog.ui)
    if(NOT EXISTS "${deps}/${source}")
        message(FATAL_ERROR "Missing team-sources/${source}. Restore team-sources from the same revision or use -DSTAR_TEAM=OFF for mock mode.")
    endif()
endforeach()
target_sources(GameUI PRIVATE "${deps}/A.cpp" "${deps}/final_pro.cpp" "${deps}/StarGems/dialogs/Ranking.cpp" "${deps}/StarGems/dialogs/rankdialog.ui")
target_include_directories(GameUI PRIVATE "${deps}" "${deps}/StarGems/dialogs")
set_target_properties(GameUI PROPERTIES AUTOUIC ON)
target_compile_definitions(GameUI PUBLIC STAR_TEAM)
