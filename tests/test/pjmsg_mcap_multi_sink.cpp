/**
    @file
    @author  Alexander Sherikov
    @copyright 2026 Alexander Sherikov. Licensed under the Apache License,
    Version 2.0. (see LICENSE or http://www.apache.org/licenses/LICENSE-2.0)
    @brief
*/

#include <memory>

#include "pjmsg_mcap_common.h"


namespace
{
    using MultiSinkType = intrometry::MultiSink<intrometry::pjmsg_mcap::Sink, intrometry::pjmsg_mcap::Sink>;

    class PjmsgMcapMultiSinkFixture : public ::testing::Test
    {
    public:
        std::filesystem::path directory_a_;
        std::filesystem::path directory_b_;
        std::unique_ptr<MultiSinkType> intrometry_sink_;
        static constexpr const char *sink_id_a_ = "multisinkmcapa";
        static constexpr const char *sink_id_b_ = "multisinkmcapb";

    public:
        PjmsgMcapMultiSinkFixture()
          : directory_a_(std::filesystem::temp_directory_path() / "intrometry_multi_sink_a"),
            directory_b_(std::filesystem::temp_directory_path() / "intrometry_multi_sink_b")
        {
            std::filesystem::remove_all(directory_a_);
            std::filesystem::remove_all(directory_b_);

            intrometry_sink_ = std::make_unique<MultiSinkType>(
                    intrometry::pjmsg_mcap::sink::Parameters(sink_id_a_).directory(directory_a_),
                    intrometry::pjmsg_mcap::sink::Parameters(sink_id_b_).directory(directory_b_));
            intrometry_sink_->initialize();
        }

        ~PjmsgMcapMultiSinkFixture()
        {
            intrometry_sink_ = nullptr;
            std::filesystem::remove_all(directory_a_);
            std::filesystem::remove_all(directory_b_);
        }
    };
}  // namespace


TEST_F(PjmsgMcapMultiSinkFixture, Simple)
{
    intrometry_tests::ArilesDebug debug{};
    intrometry_sink_->assign(debug, intrometry::Source::Parameters(/*persistent_structure=*/true));

    for (debug.size_ = 0; debug.size_ < 5; ++debug.size_)
    {
        intrometry_sink_->write(debug);
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    intrometry_sink_->retract(debug);
    intrometry_sink_ = nullptr;

    ASSERT_TRUE(intrometry_tests::checkMcap(directory_a_, sink_id_a_));
    ASSERT_TRUE(intrometry_tests::checkMcap(directory_b_, sink_id_b_));
}


TEST_F(PjmsgMcapMultiSinkFixture, Batch)
{
    const intrometry_tests::ArilesDebug debug0{};
    const intrometry_tests::ArilesDebug1 debug1{};
    intrometry_sink_->assignBatch(intrometry::Source::Parameters(/*persistent_structure=*/true), debug0, debug1);

    for (std::size_t i = 0; i < 3; ++i)
    {
        intrometry_sink_->writeBatch(0, false, debug0, debug1);
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    intrometry_sink_->flush();
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    intrometry_sink_->retractBatch(debug0, debug1);
    intrometry_sink_ = nullptr;

    ASSERT_TRUE(intrometry_tests::checkMcap(directory_a_, sink_id_a_));
    ASSERT_TRUE(intrometry_tests::checkMcap(directory_b_, sink_id_b_));
}


TEST_F(PjmsgMcapMultiSinkFixture, InitializeFailure)
{
    const std::filesystem::path directory = std::filesystem::temp_directory_path() / "intrometry_multi_sink_partial";
    std::filesystem::remove_all(directory);

    MultiSinkType partially_initialized(
            intrometry::pjmsg_mcap::sink::Parameters("multisinkmcappartial").directory(directory),
            intrometry::pjmsg_mcap::sink::Parameters(""));

    // every sink is initialized even if one of them fails, the aggregate
    // reports the combined result
    ASSERT_FALSE(partially_initialized.initialize());

    intrometry_tests::ArilesDebug debug{};
    partially_initialized.assign(debug, intrometry::Source::Parameters(/*persistent_structure=*/true));

    debug.size_ = 3;
    partially_initialized.write(debug);
    partially_initialized.flush();

    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    partially_initialized.retract(debug);

    // the sink that did initialize still receives the data
    ASSERT_TRUE(intrometry_tests::checkMcap(directory, "multisinkmcappartial"));

    std::filesystem::remove_all(directory);
}


TEST(PjmsgMcapMultiSink, ConstructorThenInitializationFailure)
{
    using SingleMultiSink = intrometry::MultiSink<intrometry::pjmsg_mcap::Sink>;
    SingleMultiSink multi_sink(intrometry::pjmsg_mcap::sink::Parameters(""));
    ASSERT_FALSE(multi_sink.initialize());
}


int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
