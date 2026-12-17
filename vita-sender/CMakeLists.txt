cmake_minimum_required(VERSION 3.10)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  if(DEFINED ENV{VITASDK})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain")
  else()
    message(FATAL_ERROR "VITASDK is not set")
  endif()
endif()

project(udraw_vita_sender C)
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)
set(CMAKE_C_STANDARD 11)

add_executable(${PROJECT_NAME} src/main.c)
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Werror=implicit-function-declaration)
target_link_libraries(${PROJECT_NAME}
  vita2d
  SceCtrl_stub SceTouch_stub SceMotion_stub SceDisplay_stub SceGxm_stub
  SceSysmodule_stub SceNet_stub SceNetCtl_stub
  SceIme_stub SceCommonDialog_stub ScePgf_stub ScePvf_stub
  SceAppMgr_stub SceAppUtil_stub
  freetype png jpeg z m c
)

vita_create_self(${PROJECT_NAME}.self ${PROJECT_NAME})
vita_create_vpk(udraw-vita-sender.vpk "UDRW00001" ${PROJECT_NAME}.self
  VERSION "00.15"
  NAME "uDraw Vita Sender"
  FILE sce_sys/icon0.png sce_sys/icon0.png
  FILE sce_sys/livearea/contents/bg.png sce_sys/livearea/contents/bg.png
  FILE sce_sys/livearea/contents/startup.png sce_sys/livearea/contents/startup.png
  FILE sce_sys/livearea/contents/template.xml sce_sys/livearea/contents/template.xml
  FILE assets/help.png assets/help.png
)
