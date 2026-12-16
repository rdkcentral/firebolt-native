# Common library with shared runtime infrastructure
add_library(firebolt-common SHARED
    src/Logging.cpp
    src/Utils.cpp
    src/OperationState.cpp
    src/EventRegistry.cpp
    FireboltObject.cpp
    src/StateFactory.cpp
    FireboltOperation.cpp
    FireboltSubscription.cpp
    operations/BoolOperation.cpp
    operations/StringOperation.cpp
    operations/IntOperation.cpp
    operations/DoubleOperation.cpp
    operations/UInt64Operation.cpp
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
