/**
    @file
    @author  Alexander Sherikov
    @copyright 2024 Alexander Sherikov. Licensed under the Apache License,
    Version 2.0. (see LICENSE or http://www.apache.org/licenses/LICENSE-2.0)

    @brief Sink class.
*/

#pragma once

#include <filesystem>

#include <ariles2/ariles.h>
#include <ariles2/adapters/std_filesystem_path.h>

#include <intrometry/sink.h>
#include <intrometry/backend/utils.h>


namespace intrometry::pjmsg_mcap
{
    namespace sink
    {
        class INTROMETRY_PUBLIC Parameters : public ariles2::DefaultBase
        {
#define ARILES2_ENTRIES(v)                                                                                             \
    ARILES2_ENTRY_(v, rate)                                                                                            \
    ARILES2_ENTRY_(v, id)                                                                                              \
    ARILES2_ENTRY_(v, directory)                                                                                       \
    ARILES2_ENTRY_(v, compression)
#include ARILES2_INITIALIZE

        public:
            /**
             * publish rate (system clock),
             * data written at higher rate is going to overwrite unpublished data
             */
            std::size_t rate_;
            /// id of the sink, disables publishing if empty
            std::string id_;


            /// output directory
            std::filesystem::path directory_;

            enum class INTROMETRY_PUBLIC Compression  // NOLINT
            {
                NONE,
                ZSTD
            } compression_;


        public:
            // cppcheck-suppress noExplicitConstructor
            Parameters(const std::string &id = "");  // NOLINT
            // cppcheck-suppress noExplicitConstructor
            Parameters(const char *id = "");  // NOLINT

            Parameters &rate(const std::size_t value);
            Parameters &id(const std::string &value);
            Parameters &directory(const std::filesystem::path &value);
            Parameters &compression(const Compression value);
        };

        class Implementation;
    }  // namespace sink


    /**
     * @brief Publish data.
     */
    class INTROMETRY_PUBLIC Sink : public SinkPIMPLBase<sink::Parameters, sink::Implementation>
    {
    public:
        using SinkPIMPLBase::assign;
        using SinkPIMPLBase::retract;
        using SinkPIMPLBase::SinkPIMPLBase;
        using SinkPIMPLBase::write;
        ~Sink();

        bool initialize();
        void assign(
                const std::string &id,
                const ariles2::DefaultBase &source,
                const Source::Parameters &parameters = Source::Parameters());
        void retract(const std::string &id, const ariles2::DefaultBase &source);
        void write(
                const std::string &id,
                const ariles2::DefaultBase &source,
                const uint64_t timestamp = 0,
                const bool skip_buffer = false);
        void flush();
    };
}  // namespace intrometry::pjmsg_mcap
