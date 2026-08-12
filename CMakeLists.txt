cmake_minimum_required(VERSION 3.10)
project(NeonTunnelRunner C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MINGW)
    # -Os: 실행 파일 크기 최적화
    # -s: 디버그 심볼 파일 완전 제거
    # -ffunction-sections -fdata-sections: 링커가 미사용 함수를 조각내어 삭제할 수 있게 설정
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Os -s -ffunction-sections -fdata-sections -static -static-libgcc -static-libstdc++")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,--gc-sections")
endif()

find_package(glfw3 REQUIRED)
find_package(OpenGL REQUIRED)
find_package(glm REQUIRED)

add_executable(NeonTunnelRunner 
    src/main.cpp 
    src/glad.c
    src/Mesh.cpp
    src/Player.cpp
    src/ObstacleManager.cpp
    src/Audio.cpp
)

target_include_directories(NeonTunnelRunner PRIVATE 
    ${CMAKE_SOURCE_DIR}/include
)

# Windows 기본 내장 사운드 라이브러리 (winmm) 링크 (용량 추가 0KB)
target_link_libraries(NeonTunnelRunner PRIVATE 
    glfw 
    OpenGL::GL 
    glm::glm
    winmm
)