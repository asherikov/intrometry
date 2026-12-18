find_package(GTest REQUIRED)
find_package(thread_supervisor REQUIRED)

set(TEST_BACKEND pjmsg_mcap)
foreach(TEST_NAME combo multi_sink intrometry)
    find_package(intrometry_${TEST_BACKEND} REQUIRED)
    find_package(pjmsg_mcap_wrapper REQUIRED)

    add_executable(test_${TEST_BACKEND}_${TEST_NAME} ${TEST_BACKEND}_${TEST_NAME}.cpp)
    target_link_libraries(test_${TEST_BACKEND}_${TEST_NAME}
        intrometry::${TEST_BACKEND}
        pjmsg_mcap_wrapper::pjmsg_mcap_wrapper
        thread_supervisor::thread_supervisor
        GTest::GTest
    )
    add_test(test_${TEST_BACKEND}_${TEST_NAME} test_${TEST_BACKEND}_${TEST_NAME})
endforeach()

find_package(intrometry_frontend REQUIRED)
add_executable(test_sink_compatibility sink_compatibility.cpp)
target_link_libraries(test_sink_compatibility
    intrometry::frontend
    GTest::GTest
)
add_test(test_sink_compatibility test_sink_compatibility)



set(TEST_BACKEND pjmsg_topic)
foreach(TEST_NAME combo multi_sink intrometry)
    find_package(rclcpp REQUIRED)
    find_package(plotjuggler_msgs REQUIRED)
    find_package(intrometry_${TEST_BACKEND} REQUIRED)

    add_executable(test_${TEST_BACKEND}_${TEST_NAME} ${TEST_BACKEND}_${TEST_NAME}.cpp)
    target_link_libraries(test_${TEST_BACKEND}_${TEST_NAME}
        intrometry::${TEST_BACKEND}
        GTest::GTest
        thread_supervisor::thread_supervisor
        rclcpp::rclcpp
        plotjuggler_msgs::plotjuggler_msgs__rosidl_typesupport_cpp
    )
    add_test(test_${TEST_BACKEND}_${TEST_NAME} test_${TEST_BACKEND}_${TEST_NAME})
endforeach()


foreach(TEST_NAME sink_base)
    add_executable(test_${TEST_NAME} ${TEST_NAME}.cpp)
    target_link_libraries(test_${TEST_NAME}
        intrometry::pjmsg_topic
        intrometry::pjmsg_mcap
        thread_supervisor::thread_supervisor
        rclcpp::rclcpp
        plotjuggler_msgs::plotjuggler_msgs__rosidl_typesupport_cpp
        GTest::GTest
    )
    add_test(test_${TEST_NAME} test_${TEST_NAME})
endforeach()

# aggregate sinks combining several backends
foreach(TEST_NAME multi_sink)
    find_package(intrometry_pjmsg_mcap REQUIRED)
    find_package(intrometry_pjmsg_topic REQUIRED)
    find_package(pjmsg_mcap_wrapper REQUIRED)
    find_package(rclcpp REQUIRED)
    find_package(plotjuggler_msgs REQUIRED)

    add_executable(test_${TEST_NAME} ${TEST_NAME}.cpp)
    target_link_libraries(test_${TEST_NAME}
        intrometry::pjmsg_mcap
        intrometry::pjmsg_topic
        pjmsg_mcap_wrapper::pjmsg_mcap_wrapper
        GTest::GTest
        thread_supervisor::thread_supervisor
        rclcpp::rclcpp
        plotjuggler_msgs::plotjuggler_msgs__rosidl_typesupport_cpp
    )
    add_test(test_${TEST_NAME} test_${TEST_NAME})
endforeach()
