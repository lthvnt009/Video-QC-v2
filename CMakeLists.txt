# CMakeLists.txt (v2.0 - Đổi tên dự án) - patched

cmake_minimum_required(VERSION 3.16)
project(VideoQCTool VERSION 2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Tự động chạy MOC, UIC, RCC của Qt
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Tìm Qt6
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network)

# Tìm OpenCV
# Nếu CMake không tự tìm thấy, bạn cần chỉ định -DOpenCV_DIR="C:/opencv/build/..."
find_package(OpenCV REQUIRED COMPONENTS core imgproc videoio)

if (OpenCV_FOUND)
    message(STATUS "OpenCV found: ${OpenCV_VERSION}")
    message(STATUS "OpenCV include dirs: ${OpenCV_INCLUDE_DIRS}")
    message(STATUS "OpenCV libs: ${OpenCV_LIBS}")
else()
    message(FATAL_ERROR "OpenCV not found. Set OpenCV_DIR or install OpenCV (or use vcpkg).")
endif()

# --- Cấu hình thư viện FFmpeg (tích hợp trực tiếp) ---
# Trỏ đến thư mục chứa các thư viện đã được biên dịch của FFmpeg
# Bạn có thể override đường dẫn này khi chạy CMake:
#   -DFFMPEG_DIR="C:/path/to/ffmpeg"
set(FFMPEG_DIR "${CMAKE_SOURCE_DIR}/ffmpeg" CACHE PATH "Path to FFmpeg folder (with include/ and lib/ subfolders)")

# include headers
if(EXISTS "${FFMPEG_DIR}/include")
    include_directories("${FFMPEG_DIR}/include")
else()
    message(WARNING "FFMPEG_DIR set to '${FFMPEG_DIR}' but include/ not found. If you don't need FFmpeg, ignore.")
endif()

# Try to locate ffmpeg libraries (avformat, avcodec, swscale, avutil)
set(FFMPEG_LIB_NAMES avformat avcodec swscale avutil)
set(FFMPEG_LIBS_FOUND "")

foreach(libname IN LISTS FFMPEG_LIB_NAMES)
    # On Windows with MSVC the library file is e.g. avformat.lib
    find_library(FOUND_${libname}
        NAMES ${libname} ${libname}.lib
        PATHS "${FFMPEG_DIR}/lib" "${FFMPEG_DIR}/lib/x64" "${FFMPEG_DIR}/lib/win64" "${FFMPEG_DIR}/lib64"
        NO_DEFAULT_PATH
    )
    if(FOUND_${libname})
        list(APPEND FFMPEG_LIBS_FOUND "${FOUND_${libname}}")
        message(STATUS "Found FFmpeg lib ${libname} -> ${FOUND_${libname}}")
    else()
        message(WARNING "FFmpeg library '${libname}' not found in ${FFMPEG_DIR}/lib. You may need to set FFMPEG_DIR or provide .lib files.")
    endif()
endforeach()

# --- Resources (.qrc) ---
qt_add_resources(RESOURCES src/resources.qrc)

# --- Source files ---
add_executable(VideoQCTool_v2.0 WIN32
    src/main.cpp
    src/types.h
    src/mainwindow.h
    src/mainwindow.cpp
    src/videowidget.h
    src/videowidget.cpp
    src/videoprocessor.h
    src/videoprocessor.cpp
    src/ffmpeg_updater.h
    src/ffmpeg_updater.cpp
    ${RESOURCES}
)

# Include OpenCV include dirs explicitly (defensive)
target_include_directories(VideoQCTool_v2.0 PRIVATE ${OpenCV_INCLUDE_DIRS})

# Link libraries
# If OpenCV provides imported targets (OpenCV::...), prefer them. Fallback to ${OpenCV_LIBS}.
if (TARGET OpenCV::opencv_core)
    message(STATUS "Linking against OpenCV imported targets.")
    target_link_libraries(VideoQCTool_v2.0 PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::Network
        OpenCV::opencv_core
        OpenCV::opencv_imgproc
        OpenCV::opencv_imgcodecs
        OpenCV::opencv_videoio
    )
else()
    message(STATUS "Linking against OpenCV libs via \${OpenCV_LIBS}.")
    target_link_libraries(VideoQCTool_v2.0 PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::Network
        ${OpenCV_LIBS}
    )
endif()

# Link FFmpeg libs if found
if(FFMPEG_LIBS_FOUND)
    target_link_libraries(VideoQCTool_v2.0 PRIVATE ${FFMPEG_LIBS_FOUND})
else()
    message(STATUS "No FFmpeg libs were linked (FFMPEG_LIBS_FOUND empty). If your project requires FFmpeg linking, set FFMPEG_DIR to a folder containing .lib files.")
endif()
