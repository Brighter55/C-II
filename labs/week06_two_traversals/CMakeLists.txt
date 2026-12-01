# Concept Lab 6 — Two Traversals, One Tree
add_executable(two_traversals
    two_traversals.cpp
    traversals.cpp
    bestiary_tree.cpp)
target_include_directories(two_traversals PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(two_traversals PRIVATE dd_sanitize_flags)

add_executable(two_traversals_tests
    tests.cpp
    traversals.cpp
    bestiary_tree.cpp)
target_include_directories(two_traversals_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(two_traversals_tests PRIVATE dd_sanitize_flags)
