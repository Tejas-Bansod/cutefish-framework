cutefish_add_client(aistudio TARGET AIStudioClient
    SOURCES aistudio.cpp
    HEADERS aistudio.h
)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
