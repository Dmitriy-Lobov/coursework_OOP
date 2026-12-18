cmake_minimum_required(VERSION 3.10)
project(PhoneBookCore LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(PhoneBookCore
    main.cpp
    Phone.h
    Contact.h
    Validator.h Validator.cpp
    IContactRepository.h
    FileContactRepository.h FileContactRepository.cpp
    ContactService.h ContactService.cpp
)
