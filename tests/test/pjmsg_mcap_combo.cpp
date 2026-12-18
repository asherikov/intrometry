/**
    @file
    @author  Alexander Sherikov
    @copyright 2024 Alexander Sherikov. Licensed under the Apache License,
    Version 2.0. (see LICENSE or http://www.apache.org/licenses/LICENSE-2.0)
    @brief
*/

#include "pjmsg_mcap_common.h"

#include <memory>


namespace
{
    class PjmsgMcapComboSinkFixture : public ::testing::Test
    {
    public:
        using ComboSinkType = intrometry::ComboSink<intrometry_tests::ArilesDebug>;

        std::filesystem::path directory_;
        std::unique_ptr<ComboSinkType> intrometry_sink_;
        static constexpr const char *sink_id_ = "combosinkfixture";

    public:
        PjmsgMcapComboSinkFixture()
          : directory_(std::filesystem::temp_directory_path() / "intrometry_combo_sink")
        {
            std::filesystem::remove_all(directory_);
            intrometry_sink_ = std::make_unique<ComboSinkType>();
            intrometry_sink_->initialize<intrometry::pjmsg_mcap::Sink>(
                    intrometry::Source::Parameters(/*persistent_structure=*/true),
                    intrometry::pjmsg_mcap::sink::Parameters(sink_id_).directory(directory_));
        }

        ~PjmsgMcapComboSinkFixture()
        {
            intrometry_sink_.reset();
            std::filesystem::remove_all(directory_);
        }
    };

    class PjmsgMcapMultiSinkFixture : public ::testing::Test
    {
    public:
        using MultiPub = intrometry::ComboSink<intrometry_tests::ArilesDebug, intrometry_tests::ArilesDebug1>;
        using MultiPubVec = std::vector<MultiPub>;
    };
}  // namespace


TEST_F(PjmsgMcapComboSinkFixture, Simple)
{
    for (intrometry_sink_->get<intrometry_tests::ArilesDebug>().size_ = 0;
         intrometry_sink_->get<intrometry_tests::ArilesDebug>().size_ < 5;
         ++intrometry_sink_->get<intrometry_tests::ArilesDebug>().size_)
    {
        intrometry_sink_->write();
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    ASSERT_TRUE(true);
}

TEST_F(PjmsgMcapComboSinkFixture, Flush)
{
    intrometry_sink_->get<intrometry_tests::ArilesDebug>().size_ = 3;
    intrometry_sink_->write();
    intrometry_sink_->flush();

    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_TRUE(true);
}

TEST_F(PjmsgMcapComboSinkFixture, ForcedSerialization)
{
    for (intrometry_sink_->get<intrometry_tests::ArilesDebug>().size_ = 0;
         intrometry_sink_->get<intrometry_tests::ArilesDebug>().size_ < 5;
         ++intrometry_sink_->get<intrometry_tests::ArilesDebug>().size_)
    {
        intrometry_sink_->write(0, true);
    }

    intrometry_sink_.reset();

    std::size_t num_messages = 0;
    ASSERT_NO_THROW(num_messages = intrometry_tests::countMcapMessages(directory_, sink_id_));
    ASSERT_EQ(num_messages, 5);
}

TEST_F(PjmsgMcapMultiSinkFixture, Multi)
{
    MultiPubVec pub_vector;

    {
        pub_vector.resize(10);
        std::size_t i = 0;
        for (MultiPub &pub : pub_vector)
        {
            std::stringstream strstream;
            strstream << "test" << i;
            pub.initialize<intrometry::pjmsg_mcap::Sink>(
                    intrometry::Source::Parameters(/*persistent_structure=*/true), strstream.str());
            ++i;
        }
    }


    for (std::size_t i = 0; i < 5; ++i)
    {
        for (MultiPub &pub : pub_vector)
        {
            pub.get<intrometry_tests::ArilesDebug>().size_ = i;
            pub.get<intrometry_tests::ArilesDebug1>().size_ = i * 10;
            pub.write();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    ASSERT_TRUE(true);
}


int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
