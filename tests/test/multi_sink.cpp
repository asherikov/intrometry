/**
    @file
    @author  Alexander Sherikov
    @copyright 2026 Alexander Sherikov. Licensed under the Apache License,
    Version 2.0. (see LICENSE or http://www.apache.org/licenses/LICENSE-2.0)
    @brief
*/

#include <memory>
#include <type_traits>
#include <utility>

#include "pjmsg_mcap_common.h"
#include "pjmsg_topic_common.h"


namespace
{
    using CrossMultiSink =
            intrometry::MultiSink<intrometry::pjmsg_mcap::Sink, intrometry::pjmsg_topic::Sink>;

    static_assert(std::is_copy_constructible_v<CrossMultiSink>);
    static_assert(std::is_move_constructible_v<CrossMultiSink>);
    static_assert(std::is_copy_assignable_v<CrossMultiSink>);
    static_assert(std::is_move_assignable_v<CrossMultiSink>);

    [[maybe_unused]] void compileTimeConstructionTest()
    {
        const CrossMultiSink original(
                intrometry::pjmsg_mcap::sink::Parameters("multisinkconstruction"),
                intrometry::pjmsg_topic::sink::Parameters("multisinkconstruction"));
        CrossMultiSink copied(original);
        CrossMultiSink moved(std::move(copied));
        copied = original;
        moved = std::move(copied);
    }

    class MultiSinkCrossFixture : public ::testing::Test, public intrometry_tests::SubscriberNode
    {
    public:
        std::filesystem::path directory_;
        std::shared_ptr<CrossMultiSink> multi_sink_;
        std::shared_ptr<intrometry::Sink> sink_;
        static constexpr const char *sink_id_ = "multisinkcross";

    public:
        MultiSinkCrossFixture()
          : directory_(std::filesystem::temp_directory_path() / "intrometry_multi_sink_cross")
        {
        }

    protected:
        void SetUp() override
        {
            std::filesystem::remove_all(directory_);
            intrometry_tests::SubscriberNode::initialize(sink_id_);

            multi_sink_ = std::make_shared<CrossMultiSink>(
                    intrometry::pjmsg_mcap::sink::Parameters(sink_id_).directory(directory_),
                    intrometry::pjmsg_topic::sink::Parameters(sink_id_));
            ASSERT_TRUE(multi_sink_->initialize());

            // an aggregate sink is a sink, so it can be used through the base API
            sink_ = multi_sink_;
        }

    public:
        ~MultiSinkCrossFixture() override
        {
            sink_ = nullptr;
            multi_sink_ = nullptr;
            std::filesystem::remove_all(directory_);
        }
    };
}  // namespace


TEST_F(MultiSinkCrossFixture, Simple)
{
    intrometry_tests::ArilesDebug debug{};
    sink_->assign(debug, intrometry::Source::Parameters(/*persistent_structure=*/true));

    for (debug.size_ = 0; debug.size_ < 5; ++debug.size_)
    {
        sink_->write(debug);
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    sink_->flush();

    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    sink_->retract(debug);
    sink_ = nullptr;
    multi_sink_ = nullptr;

    ASSERT_TRUE(intrometry_tests::checkMcap(directory_, sink_id_));
    ASSERT_TRUE(checkReceived());
}


TEST_F(MultiSinkCrossFixture, ForcedSerialization)
{
    const intrometry_tests::ArilesDebug debug{};
    sink_->assign(debug, intrometry::Source::Parameters(/*persistent_structure=*/true));

    sink_->write(debug, 0, true);
    sink_->write(debug, 0, true);

    for (std::size_t i = 0; i < 200 and values_subscription_.counter_ < 2; ++i)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    ASSERT_EQ(values_subscription_.counter_, 2);

    sink_->retract(debug);
    sink_ = nullptr;
    multi_sink_ = nullptr;

    ASSERT_EQ(intrometry_tests::countMcapMessages(directory_, sink_id_), 2);
    ASSERT_TRUE(checkReceived());
}


TEST_F(MultiSinkCrossFixture, Combo)
{
    // an aggregate sink can be combined with a data container
    const std::filesystem::path directory =
            std::filesystem::temp_directory_path() / "intrometry_multi_sink_cross_combo";
    std::filesystem::remove_all(directory);

    intrometry::ComboSink<intrometry_tests::ArilesDebug> combo;
    ASSERT_TRUE(combo.initialize<CrossMultiSink>(
            intrometry::Source::Parameters(/*persistent_structure=*/true),
            intrometry::pjmsg_mcap::sink::Parameters(sink_id_).directory(directory),
            intrometry::pjmsg_topic::sink::Parameters(sink_id_)));

    for (combo.get<intrometry_tests::ArilesDebug>().size_ = 0;
         combo.get<intrometry_tests::ArilesDebug>().size_ < 5;
         ++combo.get<intrometry_tests::ArilesDebug>().size_)
    {
        combo.write();
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    combo.flush();

    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    combo.sink_->retract(combo.get<intrometry_tests::ArilesDebug>());
    combo.sink_ = nullptr;

    ASSERT_TRUE(intrometry_tests::checkMcap(directory, sink_id_));
    ASSERT_TRUE(checkReceived());

    std::filesystem::remove_all(directory);
}


int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
