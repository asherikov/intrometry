/**
    @file
    @author  Alexander Sherikov
    @copyright 2026 Alexander Sherikov. Licensed under the Apache License,
    Version 2.0. (see LICENSE or http://www.apache.org/licenses/LICENSE-2.0)

    @brief Sink API compatibility tests.
*/

#include <cstdint>
#include <string>

#include <gtest/gtest.h>

#include <intrometry/sink.h>


namespace
{
    class TestSource : public ariles2::DefaultBase
    {
#define ARILES2_DEFAULT_ID "TestSource"
#define ARILES2_ENTRIES(v) ARILES2_TYPED_ENTRY_(v, value, int)
#include ARILES2_INITIALIZE

    public:
        ~TestSource() override = default;
    };

    class LegacySink : public intrometry::Sink
    {
    public:
        using intrometry::Sink::write;

        std::size_t write_count_ = 0;
        std::size_t forced_write_count_ = 0;
        std::size_t flush_count_ = 0;
        std::string last_id_;
        uint64_t last_timestamp_ = 0;
        bool last_skip_buffer_ = false;

        bool initialize() override
        {
            return (true);
        }

        void assign(
                const std::string & /*id*/,
                const ariles2::DefaultBase & /*source*/,
                const intrometry::Source::Parameters & /*parameters*/) override
        {
        }

        void retract(const std::string & /*id*/, const ariles2::DefaultBase & /*source*/) override
        {
        }

        void write(
                const std::string &id,
                const ariles2::DefaultBase & /*source*/,
                const uint64_t timestamp,
                const bool skip_buffer) override
        {
            ++write_count_;
            if (skip_buffer)
            {
                ++forced_write_count_;
            }
            last_id_ = id;
            last_timestamp_ = timestamp;
            last_skip_buffer_ = skip_buffer;
        }

        void flush() override
        {
            ++flush_count_;
        }
    };

    class VirtualOverloadSink : public LegacySink
    {
    public:
        using LegacySink::write;

        std::size_t overloaded_write_count_ = 0;
        bool last_skip_buffer_ = false;

        void write(
                const std::string &id,
                const ariles2::DefaultBase &source,
                const uint64_t timestamp,
                const bool skip_buffer) override
        {
            ++overloaded_write_count_;
            last_skip_buffer_ = skip_buffer;
            LegacySink::write(id, source, timestamp, skip_buffer);
        }
    };
}  // namespace


TEST(SinkCompatibility, WriteForwardsForceSerialization)
{
    LegacySink legacy_sink;
    intrometry::Sink &sink = legacy_sink;
    const TestSource source{};

    sink.write(source, 11);
    EXPECT_EQ(legacy_sink.write_count_, 1U);
    EXPECT_EQ(legacy_sink.forced_write_count_, 0U);
    EXPECT_EQ(legacy_sink.flush_count_, 0U);
    EXPECT_FALSE(legacy_sink.last_skip_buffer_);
    EXPECT_TRUE(legacy_sink.last_id_.empty());
    EXPECT_EQ(legacy_sink.last_timestamp_, 11U);

    sink.write("explicit", source, 12);
    EXPECT_EQ(legacy_sink.write_count_, 2U);
    EXPECT_EQ(legacy_sink.forced_write_count_, 0U);
    EXPECT_EQ(legacy_sink.flush_count_, 0U);
    EXPECT_FALSE(legacy_sink.last_skip_buffer_);
    EXPECT_EQ(legacy_sink.last_id_, "explicit");
    EXPECT_EQ(legacy_sink.last_timestamp_, 12U);

    sink.write(source, 13, true);
    EXPECT_EQ(legacy_sink.write_count_, 3U);
    EXPECT_EQ(legacy_sink.forced_write_count_, 1U);
    EXPECT_EQ(legacy_sink.flush_count_, 0U);
    EXPECT_TRUE(legacy_sink.last_skip_buffer_);
    EXPECT_TRUE(legacy_sink.last_id_.empty());
    EXPECT_EQ(legacy_sink.last_timestamp_, 13U);

    sink.write("explicit", source, 14, true);
    EXPECT_EQ(legacy_sink.write_count_, 4U);
    EXPECT_EQ(legacy_sink.forced_write_count_, 2U);
    EXPECT_EQ(legacy_sink.flush_count_, 0U);
    EXPECT_TRUE(legacy_sink.last_skip_buffer_);
    EXPECT_EQ(legacy_sink.last_id_, "explicit");
    EXPECT_EQ(legacy_sink.last_timestamp_, 14U);
}


TEST(SinkCompatibility, VirtualWriteOverride)
{
    VirtualOverloadSink overloaded_sink;
    intrometry::Sink &sink = overloaded_sink;
    const TestSource source{};

    sink.write(source, 15, true);
    EXPECT_EQ(overloaded_sink.overloaded_write_count_, 1U);
    EXPECT_TRUE(overloaded_sink.last_skip_buffer_);
    EXPECT_EQ(overloaded_sink.write_count_, 1U);
    EXPECT_EQ(overloaded_sink.forced_write_count_, 1U);
    EXPECT_EQ(overloaded_sink.last_timestamp_, 15U);

    sink.write(std::string(), source, 16);
    EXPECT_EQ(overloaded_sink.overloaded_write_count_, 2U);
    EXPECT_FALSE(overloaded_sink.last_skip_buffer_);
    EXPECT_EQ(overloaded_sink.write_count_, 2U);
    EXPECT_EQ(overloaded_sink.forced_write_count_, 1U);
    EXPECT_EQ(overloaded_sink.last_timestamp_, 16U);

    sink.write("explicit", source, 17, false);
    EXPECT_EQ(overloaded_sink.overloaded_write_count_, 3U);
    EXPECT_FALSE(overloaded_sink.last_skip_buffer_);
    EXPECT_EQ(overloaded_sink.write_count_, 3U);
    EXPECT_EQ(overloaded_sink.forced_write_count_, 1U);
    EXPECT_EQ(overloaded_sink.last_id_, "explicit");
    EXPECT_EQ(overloaded_sink.last_timestamp_, 17U);
}


TEST(SinkCompatibility, BatchWriteForwardsForceSerialization)
{
    LegacySink sink;
    const TestSource first{};
    const TestSource second{};

    sink.writeBatch(20, first, second);
    EXPECT_EQ(sink.write_count_, 2U);
    EXPECT_EQ(sink.forced_write_count_, 0U);
    EXPECT_EQ(sink.flush_count_, 0U);

    sink.writeBatch(21, false, first, second);
    EXPECT_EQ(sink.write_count_, 4U);
    EXPECT_EQ(sink.forced_write_count_, 0U);
    EXPECT_EQ(sink.flush_count_, 0U);

    sink.writeBatch(22, true, first, second);
    EXPECT_EQ(sink.write_count_, 6U);
    EXPECT_EQ(sink.forced_write_count_, 2U);
    EXPECT_EQ(sink.flush_count_, 0U);
}


int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return (RUN_ALL_TESTS());
}
