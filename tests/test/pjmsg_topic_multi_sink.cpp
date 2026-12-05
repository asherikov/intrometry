/**
    @file
    @author  Alexander Sherikov
    @copyright 2026 Alexander Sherikov. Licensed under the Apache License,
    Version 2.0. (see LICENSE or http://www.apache.org/licenses/LICENSE-2.0)
    @brief
*/

#include <memory>
#include <vector>

#include "pjmsg_topic_common.h"


namespace
{
    using MultiSinkType = intrometry::MultiSink;

    class PjmsgTopicMultiSinkFixture : public ::testing::Test, public intrometry_tests::SubscriberNode
    {
    public:
        intrometry_tests::SubscriberNode subscriber_b_;
        std::unique_ptr<MultiSinkType> intrometry_sink_;
        static constexpr const char *sink_id_a_ = "multisinktopica";
        static constexpr const char *sink_id_b_ = "multisinktopicb";

    public:
        PjmsgTopicMultiSinkFixture()
        {
            intrometry_tests::SubscriberNode::initialize(sink_id_a_);
            subscriber_b_.initialize(sink_id_b_);

            auto sink_a = std::make_shared<intrometry::pjmsg_topic::Sink>(
                    intrometry::pjmsg_topic::sink::Parameters(sink_id_a_));
            auto sink_b = std::make_shared<intrometry::pjmsg_topic::Sink>(
                    intrometry::pjmsg_topic::sink::Parameters(sink_id_b_));
            intrometry_sink_ = std::make_unique<MultiSinkType>(
                    std::vector<std::shared_ptr<intrometry::Sink>>{sink_a, sink_b});
            intrometry_sink_->initialize();
        }
    };
}  // namespace


TEST_F(PjmsgTopicMultiSinkFixture, Simple)
{
    intrometry_tests::ArilesDebug debug{};
    intrometry_sink_->assign(debug, intrometry::Source::Parameters(/*persistent_structure=*/true));

    for (debug.size_ = 0; debug.size_ < 5; ++debug.size_)
    {
        intrometry_sink_->write(debug);
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    intrometry_sink_->flush();

    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    intrometry_sink_->retract(debug);

    ASSERT_TRUE(checkReceived());
    ASSERT_TRUE(subscriber_b_.checkReceived());
}


TEST_F(PjmsgTopicMultiSinkFixture, Batch)
{
    const intrometry_tests::ArilesDebug debug0{};
    const intrometry_tests::ArilesDebug1 debug1{};
    intrometry_sink_->assignBatch(intrometry::Source::Parameters(/*persistent_structure=*/true), debug0, debug1);

    for (std::size_t i = 0; i < 3; ++i)
    {
        intrometry_sink_->writeBatch(0, debug0, debug1);
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    intrometry_sink_->flush();

    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    intrometry_sink_->retractBatch(debug0, debug1);

    ASSERT_TRUE(checkReceived());
    ASSERT_TRUE(subscriber_b_.checkReceived());
}


int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
