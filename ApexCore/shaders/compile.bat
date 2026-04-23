@echo off
echo Compiling Shaders...
glslc triangle.vert -o triangle.vert.spv
glslc triangle.frag -o triangle.frag.spv
echo Done!
pause