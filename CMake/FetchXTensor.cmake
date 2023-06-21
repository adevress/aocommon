#Allow overriding XTensor versions, e.g., for testing a new version in DP3.
#For avoiding ODR violations, repositories that use aocommon should not override
#these versions in their master branch. That way, the XTensor versions will
#be equal in all repositories.
if (NOT XTL_GIT_TAG)
  set(XTL_GIT_TAG b3d0091a77af52f1b479b5b768260be4873aa8a7)
endif()
if (NOT XSIMD_GIT_TAG)
  set(XSIMD_GIT_TAG 2f5eddf8912c7e2527f0c50895c7560b964d29af)
endif()
if (NOT XTENSOR_GIT_TAG)
  set(XTENSOR_GIT_TAG 0.24.2)
endif()

include(FetchContent)

# Checking out a specific git commit hash does not (always) work when
# GIT_SHALLOW is TRUE. See the documentation for GIT_TAG in
# https://cmake.org/cmake/help/latest/module/ExternalProject.html
# -> If the GIT_TAG is a commit hash, use a non-shallow clone.
string(LENGTH "${XTL_GIT_TAG}" XTL_TAG_LENGTH)
string(LENGTH "${XSIMD_GIT_TAG}" XSIMD_TAG_LENGTH)
string(LENGTH "${XTENSOR_GIT_TAG}" XTENSOR_TAG_LENGTH)

set(XTL_SHALLOW TRUE)
set(XSIMD_SHALLOW TRUE)
set(XTENSOR_SHALLOW TRUE)

if(XTL_TAG_LENGTH EQUAL 40 AND XTL_GIT_TAG MATCHES "^[0-9a-f]+$")
  set(XTL_SHALLOW FALSE)
endif()
if(XSIMD_TAG_LENGTH EQUAL 40 AND XSIMD_GIT_TAG MATCHES "^[0-9a-f]+$")
  set(XSIMD_SHALLOW FALSE)
endif()
if(XTENSOR_TAG_LENGTH EQUAL 40 AND XSIMD_GIT_TAG MATCHES "^[0-9a-f]+$")
  set(XTENSOR_SHALLOW FALSE)
endif()

FetchContent_Declare(
  xtl
  GIT_REPOSITORY https://github.com/xtensor-stack/xtl.git
  GIT_SHALLOW ${XTL_SHALLOW}
  GIT_TAG ${XTL_GIT_TAG})
FetchContent_Declare(
  xsimd
  GIT_REPOSITORY https://github.com/xtensor-stack/xsimd.git
  GIT_SHALLOW ${XSIMD_SHALLOW}
  GIT_TAG ${XSIMD_GIT_TAG})
FetchContent_Declare(
  xtensor
  GIT_REPOSITORY https://github.com/xtensor-stack/xtensor.git
  GIT_SHALLOW ${XTENSOR_SHALLOW}
  GIT_TAG ${XTENSOR_GIT_TAG})

# Ensure XTensor headers are included as system headers.
foreach(LIB xtl;xsimd;xtensor)
  FetchContent_MakeAvailable(${LIB})
  get_target_property(IID ${LIB} INTERFACE_INCLUDE_DIRECTORIES)
  set_target_properties(${LIB} PROPERTIES INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${IID}")
endforeach()