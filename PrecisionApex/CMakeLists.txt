add_executable(PrecisionApex src/main.cpp)

# Link the Game to the Engine
target_link_libraries(PrecisionApex PRIVATE ApexCore)