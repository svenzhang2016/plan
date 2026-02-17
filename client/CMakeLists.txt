cmake_minimum_required(VERSION 3.16)

project(PlanClient LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(Qt6_DIR "D:/Qt6/6.8.0/msvc2022_64/lib/cmake/Qt6")
list(APPEND CMAKE_PREFIX_PATH "D:/Qt6/6.8.0/msvc2022_64")

find_package(Qt6 REQUIRED COMPONENTS Quick Sql Network)

qt_standard_project_setup()

qt_add_executable(PlanClient
    app/main.cpp
    app/db/database.cpp
    app/db/database.h
    app/db/migrations.cpp
    app/db/migrations.h
    app/db/repositories/taskrepository.cpp
    app/db/repositories/taskrepository.h
    app/sync/syncmanager.cpp
    app/sync/syncmanager.h
    app/models/taskmodel.cpp
    app/models/taskmodel.h
)

qt_add_qml_module(PlanClient
    URI Plan
    VERSION 1.0
    QML_FILES
        app/qml/Main.qml
)

target_include_directories(PlanClient PRIVATE app)

target_link_libraries(PlanClient
    PRIVATE Qt6::Quick Qt6::Sql Qt6::Network
)
