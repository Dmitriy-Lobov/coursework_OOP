cmake_minimum_required(VERSION 3.14)
project(PhoneBookCore LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Ищем Qt5
find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets Sql)

add_executable(PhoneBookGui
    main.cpp
    Validator.cpp
    FileContactRepository.cpp
    ContactService.cpp
    DbContactRepository.cpp
    MainWindow.cpp
    ContactDialog.cpp
    ContactTableModel.cpp

    Phone.h
    Contact.h
    Validator.h
    IContactRepository.h
    FileContactRepository.h
    ContactService.h
    DbContactRepository.h
    MainWindow.h
    ContactDialog.h
    ContactTableModel.h
)

target_link_libraries(PhoneBookGui PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
    Qt5::Sql
)
