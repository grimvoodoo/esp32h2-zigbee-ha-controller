# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "/opt/esp/esp-idf/components/bootloader/subproject")
  file(MAKE_DIRECTORY "/opt/esp/esp-idf/components/bootloader/subproject")
endif()
file(MAKE_DIRECTORY
  "/home/acleveland/repo/esp32h2-zigbee-ha-controller/remote/build/bootloader"
  "/home/acleveland/repo/esp32h2-zigbee-ha-controller/remote/build/bootloader-prefix"
  "/home/acleveland/repo/esp32h2-zigbee-ha-controller/remote/build/bootloader-prefix/tmp"
  "/home/acleveland/repo/esp32h2-zigbee-ha-controller/remote/build/bootloader-prefix/src/bootloader-stamp"
  "/home/acleveland/repo/esp32h2-zigbee-ha-controller/remote/build/bootloader-prefix/src"
  "/home/acleveland/repo/esp32h2-zigbee-ha-controller/remote/build/bootloader-prefix/src/bootloader-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/home/acleveland/repo/esp32h2-zigbee-ha-controller/remote/build/bootloader-prefix/src/bootloader-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/home/acleveland/repo/esp32h2-zigbee-ha-controller/remote/build/bootloader-prefix/src/bootloader-stamp${cfgdir}") # cfgdir has leading slash
endif()
