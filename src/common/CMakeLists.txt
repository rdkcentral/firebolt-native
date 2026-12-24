# Common library with shared runtime infrastructure
#
# Built STATIC as a build-time helper only. src/core links this archive into
# libfirebolt-core with --whole-archive so every public common object is
# deployed inside the core shared library; consumers do not link this target.
add_library(firebolt-common STATIC
    src/Logging.cpp
    src/Utils.cpp
    src/OperationState.cpp
    src/CallbackDispatcher.cpp
    src/EventRegistry.cpp
    FireboltObject.cpp
    StateFactory.cpp
    FireboltOperation.cpp
    FireboltSubscription.cpp
    operations/BoolOperation.cpp
    operations/StringOperation.cpp
    operations/IntOperation.cpp
    operations/DoubleOperation.cpp
    operations/UInt64Operation.cpp
    operations/StringArrayOperation.cpp
    subscriptions/BoolSubscription.cpp
    subscriptions/StringSubscription.cpp
    subscriptions/UInt64Subscription.cpp
    subscriptions/StringArraySubscription.cpp
)

target_include_directories(firebolt-common PUBLIC
    include
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(firebolt-common PUBLIC
    nlohmann_json::nlohmann_json
)
