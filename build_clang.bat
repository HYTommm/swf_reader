@echo off
setlocal

:: clang-cl Release build with ThinLTO (second build option; the sln is first).
:: Output: build_clang\swf_reader.exe

set "VS_PATH=C:\Program Files\Microsoft Visual Studio\2022\Community"
if not exist "%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat" (
    echo VS 2022 not found at %VS_PATH%
    exit /b 1
)
call "%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1

set "LLVM_PATH=%VS_PATH%\VC\Tools\Llvm\bin"
if not exist "%LLVM_PATH%\clang-cl.exe" (
    echo clang-cl not found at %LLVM_PATH%
    exit /b 1
)
set "PATH=%LLVM_PATH%;%PATH%"

cd /d "%~dp0"
set "OUTDIR=build_clang"
if not exist "%OUTDIR%" mkdir "%OUTDIR%"

set "CLANG=%LLVM_PATH%\clang-cl.exe"
set "CXXFLAGS=--target=x86_64-pc-windows-msvc /std:c++latest /O2 /MT /DNDEBUG /EHsc /D_CONSOLE /DLZMA_API_STATIC /DZLIB_WINAPI /Iswf_reader /Iswf_reader\liblzma\include /Iswf_reader\zlib\include /D_CRT_SECURE_NO_WARNINGS /W3 -flto=thin -fuse-ld=lld"

set "BUILD_FAILED=0"
for %%f in (
    swf_reader\Actions\action_base.cpp
    swf_reader\Actions\action_reader.cpp
    swf_reader\ClipActions\clip_actions_stream_ext.cpp
    swf_reader\Data\color_stream_ext.cpp
    swf_reader\Data\color_transform_stream_ext.cpp
    swf_reader\Describe\describe_bitmaps.cpp
    swf_reader\Describe\describe_filters.cpp
    swf_reader\Describe\describe_morph_shapes.cpp
    swf_reader\Describe\describe_shapes.cpp
    swf_reader\Describe\describe_sprite.cpp
    swf_reader\Describe\describe_tags.cpp
    swf_reader\Describe\describe_values.cpp
    swf_reader\Describe\text_dump.cpp
    swf_reader\Filters\filter_factory.cpp
    swf_reader\Filters\filter_reader.cpp
    swf_reader\Filters\filter_stream_ext.cpp
    swf_reader\ShapeMorphing\MorphFillStyles\morph_fillstyle_reader.cpp
    swf_reader\ShapeMorphing\morph_fillstyle_stream_ext.cpp
    swf_reader\ShapeMorphing\morph_linestyle_stream_ext.cpp
    swf_reader\Shapes\FillStyles\fillstyle_rgb_reader.cpp
    swf_reader\Shapes\FillStyles\fillstyle_rgba_reader.cpp
    swf_reader\Shapes\Records\shape_record_reader.cpp
    swf_reader\Shapes\fillstyle_stream_ext.cpp
    swf_reader\Shapes\linestyle_stream_ext.cpp
    swf_reader\Shapes\shape_record_stream_ext.cpp
    swf_reader\Tags\swf_tag_base.cpp
    swf_reader\Tags\swf_tag_deserializer.cpp
    swf_reader\Tags\tag_stream_ext.cpp
    swf_reader\my_main.cpp
    swf_reader\swf_file.cpp
    swf_reader\swf_stream_reader.cpp
    swf_reader\swf_stream_reader_ext.cpp
    swf_reader\swf_zip.cpp
) do (
    echo Compiling %%f
    "%CLANG%" %CXXFLAGS% /c "%%f" /Fo%OUTDIR%\
    if errorlevel 1 set "BUILD_FAILED=1"
)

if "%BUILD_FAILED%"=="1" (
    echo === build failed ===
    exit /b 1
)

set "LIBS=swf_reader\liblzma\lib\x64\liblzma.lib swf_reader\zlib\lib\zlibstatic.lib"
"%CLANG%" %CXXFLAGS% %OUTDIR%\*.obj %LIBS% /Fe"%OUTDIR%\swf_reader.exe" /link /SUBSYSTEM:CONSOLE
if errorlevel 1 (
    echo === link failed ===
    exit /b 1
)
echo === build ok: %OUTDIR%\swf_reader.exe ===
