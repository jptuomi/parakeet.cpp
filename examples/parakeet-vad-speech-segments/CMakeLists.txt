set(TARGET parakeet-vad-speech-segments)
add_executable(${TARGET} parakeet-vad-speech-segments.cpp)

include(DefaultTargetOptions)

target_link_libraries(${TARGET} PRIVATE common parakeet ${FFMPEG_LIBRARIES} ${CMAKE_THREAD_LIBS_INIT})

install(TARGETS ${TARGET} RUNTIME)
