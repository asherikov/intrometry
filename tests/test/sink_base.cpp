/**
    @file
    @author  Alexander Sherikov
    @copyright 2024 Alexander Sherikov. Licensed under the Apache License,
    Version 2.0. (see LICENSE or http://www.apache.org/licenses/LICENSE-2.0)
    @brief
*/

#include <intrometry/pjmsg_mcap/all.h>
#include <intrometry/pjmsg_topic/all.h>
#include "pjmsg_topic_common.h"


namespace
{
    class SinkBase : public ::testing::Test, public intrometry_tests::SubscriberNode
    {
    public:
        static constexpr const char *sink_id_ = "sinkbase";
        std::shared_ptr<intrometry::pjmsg_mcap::Sink> sink_mcap_;
        std::shared_ptr<intrometry::pjmsg_topic::Sink> sink_topic_;
        std::shared_ptr<intrometry::Sink> sink_;

    protected:
        void SetUp() override
        {
            intrometry_tests::SubscriberNode::initialize(sink_id_);
            sink_mcap_ = std::make_shared<intrometry::pjmsg_mcap::Sink>(sink_id_);
            sink_topic_ = std::make_shared<intrometry::pjmsg_topic::Sink>(sink_id_);

            ASSERT_TRUE(sink_mcap_->initialize());
            ASSERT_TRUE(sink_topic_->initialize());
        }

        [[nodiscard]] bool waitForTopicPublisher() const
        {
            for (std::size_t i = 0;
                 i < 200 and values_subscription_.subscription_->get_publisher_count() == 0;
                 ++i)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
            return (values_subscription_.subscription_->get_publisher_count() > 0);
        }

        [[nodiscard]] bool waitForTopicValues(const std::size_t count) const
        {
            for (std::size_t i = 0; i < 200 and values_subscription_.counter_ < count; ++i)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
            return (values_subscription_.counter_ >= count);
        }

        void useSink()
        {
            intrometry_tests::ArilesDebug debug{};
            sink_->assign(debug);

            for (debug.size_ = 0; debug.size_ < 5; ++debug.size_)
            {
                sink_->write(debug);
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            sink_->retract(debug);
        }

        void useSinkFlush()
        {
            intrometry_tests::ArilesDebug debug{};
            sink_->assign(debug);

            debug.size_ = 3;
            sink_->write(debug);
            sink_->flush();

            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            sink_->retract(debug);
        }

        void useSinkForcedSerialization()
        {
            intrometry_tests::ArilesDebug debug{};
            sink_->assign(debug);

            // writes in quick succession: forced serialization must preserve
            // all of them
            for (debug.size_ = 0; debug.size_ < 5; ++debug.size_)
            {
                sink_->write(debug, 0, true);
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            sink_->retract(debug);
        }
    };
}  // namespace


TEST_F(SinkBase, MCAP)
{
    sink_ = sink_mcap_;
    useSink();
    ASSERT_TRUE(true);
}

TEST_F(SinkBase, Topic)
{
    ASSERT_TRUE(waitForTopicPublisher());
    sink_ = sink_topic_;
    useSink();
    ASSERT_TRUE(checkReceived());
}

TEST_F(SinkBase, MCAPFlush)
{
    sink_ = sink_mcap_;
    useSinkFlush();
    ASSERT_TRUE(true);
}

TEST_F(SinkBase, TopicFlush)
{
    ASSERT_TRUE(waitForTopicPublisher());
    sink_ = sink_topic_;
    useSinkFlush();

    const auto messages = values_subscription_.messages();
    ASSERT_FALSE(messages.empty());
    ASSERT_GE(messages.back().values.size(), 2U);
    EXPECT_DOUBLE_EQ(messages.back().values.at(1), 3.0);
}

TEST_F(SinkBase, MCAPForcedSerialization)
{
    sink_ = sink_mcap_;
    useSinkForcedSerialization();
    ASSERT_TRUE(true);
}

TEST_F(SinkBase, TopicForcedSerialization)
{
    ASSERT_TRUE(waitForTopicPublisher());
    sink_ = sink_topic_;
    useSinkForcedSerialization();
    ASSERT_TRUE(waitForTopicValues(5));

    const auto messages = values_subscription_.messages();
    ASSERT_EQ(messages.size(), 5U);
    for (std::size_t i = 0; i < messages.size(); ++i)
    {
        ASSERT_GE(messages.at(i).values.size(), 2U);
        EXPECT_DOUBLE_EQ(messages.at(i).values.at(1), static_cast<double>(i));
    }
    ASSERT_TRUE(checkReceived());
}

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    testing::InitGoogleTest(&argc, argv);
    const int result = RUN_ALL_TESTS();
    rclcpp::shutdown();
    return result;
}
