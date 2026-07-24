################################################################################
# MSYS2 / MinGW: use the same std::filesystem as openFrameworks core (gnu++17).
# Do not define OF_USE_EXPERIMENTAL_FS — it breaks linking against libopenFrameworks.
################################################################################

# M_PI and friends are not defined by default in strict ISO mode on MinGW.
PROJECT_DEFINES += _USE_MATH_DEFINES

