cmake_minimum_required(VERSION 3.16)
project(qt48_qml_syntax LANGUAGES CXX)
find_package(Qt5 REQUIRED COMPONENTS Core)
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/include/private" "${CMAKE_BINARY_DIR}/include/QtGui")
file(GLOB PARSER_HEADERS "${CMAKE_CURRENT_SOURCE_DIR}/*_p.h")
foreach(header ${PARSER_HEADERS})
    configure_file("${header}" "${CMAKE_BINARY_DIR}/include/private/" COPYONLY)
endforeach()
# Only QtCore is used. Qt4's parser included QApplication for qApp->translate;
# QCoreApplication supplies the same static translation call in this host check.
file(WRITE "${CMAKE_BINARY_DIR}/include/QtGui/QApplication" "#include <QCoreApplication>\n")
add_executable(qml4check check.cpp qdeclarativejsparser.cpp qdeclarativejsgrammar.cpp
    qdeclarativejslexer.cpp qdeclarativejsengine_p.cpp qdeclarativejsast.cpp qdeclarativejsastvisitor.cpp)
target_include_directories(qml4check PRIVATE "${CMAKE_BINARY_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(qml4check PRIVATE Qt5::Core)
target_compile_definitions(qml4check PRIVATE qMalloc=malloc qRealloc=realloc qFree=free)
target_compile_options(qml4check PRIVATE -Wno-deprecated-declarations -include cstdlib)
enable_testing()
file(GLOB PASSPORT_QML "${CMAKE_CURRENT_SOURCE_DIR}/../../native/assets/passport/*.qml")
add_test(NAME qt4_passport_pages COMMAND qml4check ${PASSPORT_QML})
add_test(NAME qt4_qml_pages COMMAND qml4check
    "${CMAKE_CURRENT_SOURCE_DIR}/../../native/assets/main.qml"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../native/assets/VideoPage.qml"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../native/assets/AccountPage.qml")
add_test(NAME qt4_rejects_property_block COMMAND qml4check "${CMAKE_CURRENT_SOURCE_DIR}/invalid-property.qml")
set_tests_properties(qt4_rejects_property_block PROPERTIES WILL_FAIL TRUE)
