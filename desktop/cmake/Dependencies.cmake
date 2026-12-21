# Dipendenze fissate a un tag: aggiornarle è una scelta esplicita, mai automatica.
include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

FetchContent_Declare(juce
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG        8.0.18-security
  GIT_SHALLOW    TRUE)

# NeuralAmpModelerCore (MIT). Serve solo il sottomodulo Eigen; nlohmann/json è nel repository.
FetchContent_Declare(namcore
  GIT_REPOSITORY https://github.com/sdatkinson/NeuralAmpModelerCore.git
  GIT_TAG        v0.6.0
  GIT_SHALLOW    TRUE
  GIT_SUBMODULES Dependencies/eigen
  SOURCE_SUBDIR  _no_cmake_) # scarica soltanto: la libreria la definiamo noi qui sotto

FetchContent_Declare(catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG        v3.16.1
  GIT_SHALLOW    TRUE)

# SDK WebView2 (pacchetto NuGet, BSD): serve a JUCE per l'interfaccia web, collegato staticamente.
# FindWebView2 di JUCE cerca una cartella "*Microsoft.Web.WebView2*" in JUCE_WEBVIEW2_PACKAGE_LOCATION.
set(WEBVIEW2_VERSION 1.0.4402.50)
FetchContent_Declare(webview2
  URL https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/${WEBVIEW2_VERSION}/microsoft.web.webview2.${WEBVIEW2_VERSION}.nupkg
  URL_HASH SHA256=ce932a5fc2e49a050839434eec3d31f8ff0b7cb8e2ffcc79cb541b256f4b1f2b
  DOWNLOAD_NAME webview2.zip
  SOURCE_DIR ${CMAKE_BINARY_DIR}/_deps/webview2/Microsoft.Web.WebView2.${WEBVIEW2_VERSION}
  SOURCE_SUBDIR _no_cmake_)

FetchContent_MakeAvailable(juce catch2 namcore webview2)
set(JUCE_WEBVIEW2_PACKAGE_LOCATION ${CMAKE_BINARY_DIR}/_deps/webview2)

# NAM core: non usiamo il suo CMakeLists (compila anche i suoi tool); creiamo una libreria statica.
file(GLOB NAM_SOURCES "${namcore_SOURCE_DIR}/NAM/*.cpp" "${namcore_SOURCE_DIR}/NAM/*/*.cpp")
add_library(NeuralAmpModelerCore STATIC ${NAM_SOURCES})
target_include_directories(NeuralAmpModelerCore SYSTEM PUBLIC
  "${namcore_SOURCE_DIR}"
  "${namcore_SOURCE_DIR}/NAM"
  "${namcore_SOURCE_DIR}/Dependencies/eigen"
  "${namcore_SOURCE_DIR}/Dependencies/nlohmann")
target_compile_definitions(NeuralAmpModelerCore PUBLIC NAM_SAMPLE_FLOAT NAM_ENABLE_A2_FAST NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_features(NeuralAmpModelerCore PUBLIC cxx_std_20)
if(MSVC)
  target_compile_options(NeuralAmpModelerCore PRIVATE /W0 /bigobj)
endif()
set(NAM_EXAMPLE_MODELS_DIR "${namcore_SOURCE_DIR}/example_models" CACHE INTERNAL "")
