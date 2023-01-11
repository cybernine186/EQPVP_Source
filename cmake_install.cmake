# Install script for directory: /home/eqemu/server_source

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "/usr/local")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "RelWithDebInfo")
  endif()
  message(STATUS "Install configuration: \"${CMAKE_INSTALL_CONFIG_NAME}\"")
endif()

# Set the component getting installed.
if(NOT CMAKE_INSTALL_COMPONENT)
  if(COMPONENT)
    message(STATUS "Install component: \"${COMPONENT}\"")
    set(CMAKE_INSTALL_COMPONENT "${COMPONENT}")
  else()
    set(CMAKE_INSTALL_COMPONENT)
  endif()
endif()

# Install shared libraries without execute permission?
if(NOT DEFINED CMAKE_INSTALL_SO_NO_EXE)
  set(CMAKE_INSTALL_SO_NO_EXE "1")
endif()

# Is this installation the result of a crosscompile?
if(NOT DEFINED CMAKE_CROSSCOMPILING)
  set(CMAKE_CROSSCOMPILING "FALSE")
endif()

# Set default install directory permissions.
if(NOT DEFINED CMAKE_OBJDUMP)
  set(CMAKE_OBJDUMP "/usr/bin/objdump")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for each subdirectory.
  include("/home/eqemu/server_source/common/cmake_install.cmake")
  include("/home/eqemu/server_source/libs/cmake_install.cmake")
  include("/home/eqemu/server_source/submodules/fmt/cmake_install.cmake")
  include("/home/eqemu/server_source/submodules/libuv/cmake_install.cmake")
  include("/home/eqemu/server_source/libs/zlibng/cmake_install.cmake")
  include("/home/eqemu/server_source/submodules/recastnavigation/cmake_install.cmake")
  include("/home/eqemu/server_source/shared_memory/cmake_install.cmake")
  include("/home/eqemu/server_source/world/cmake_install.cmake")
  include("/home/eqemu/server_source/zone/cmake_install.cmake")
  include("/home/eqemu/server_source/ucs/cmake_install.cmake")
  include("/home/eqemu/server_source/queryserv/cmake_install.cmake")
  include("/home/eqemu/server_source/eqlaunch/cmake_install.cmake")
  include("/home/eqemu/server_source/loginserver/cmake_install.cmake")
  include("/home/eqemu/server_source/client_files/cmake_install.cmake")

endif()

if(CMAKE_INSTALL_COMPONENT)
  set(CMAKE_INSTALL_MANIFEST "install_manifest_${CMAKE_INSTALL_COMPONENT}.txt")
else()
  set(CMAKE_INSTALL_MANIFEST "install_manifest.txt")
endif()

string(REPLACE ";" "\n" CMAKE_INSTALL_MANIFEST_CONTENT
       "${CMAKE_INSTALL_MANIFEST_FILES}")
file(WRITE "/home/eqemu/server_source/${CMAKE_INSTALL_MANIFEST}"
     "${CMAKE_INSTALL_MANIFEST_CONTENT}")
