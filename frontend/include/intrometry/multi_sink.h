/**
    @file
    @author  Alexander Sherikov
    @copyright 2026 Alexander Sherikov. Licensed under the Apache License,
    Version 2.0. (see LICENSE or http://www.apache.org/licenses/LICENSE-2.0)

    @brief Multi sink: several sinks treated as one.
*/

#pragma once

#include <memory>
#include <utility>
#include <vector>

#include "sink.h"


namespace intrometry
{
    /**
     * @brief Multi sink: several sinks treated as one.
     *
     * Every operation is forwarded to all included sinks, e.g., a write to the
     * multi sink results in a write to each of the included sinks. This makes
     * it possible to publish the same telemetry to several backends or to
     * several destinations of a single backend.
     *
     * @note Sinks are provided at runtime through the Sink interface, so
     * different backends and destinations can be combined.
     *
     * @ingroup API
     */
    class MultiSink : public Sink
    {
    public:
        using Sink::assign;
        using Sink::retract;
        using Sink::write;

    public:
        /// Create and initialize a multi sink, one constructor argument per sink.
        /// @tparam t_Sinks Sink types to instantiate.
        /// @return initialized multi sink, or nullptr if initialization fails.
        template <class... t_Sinks, class... t_Args>
        static std::shared_ptr<MultiSink> create(t_Args &&...args)
        {
            static_assert(
                    sizeof...(t_Sinks) == sizeof...(t_Args),
                    "intrometry::MultiSink::create requires exactly one argument per sink");
            auto multi_sink = std::make_shared<MultiSink>(
                    std::vector<std::shared_ptr<Sink>>{std::make_shared<t_Sinks>(std::forward<t_Args>(args))...});
            if (not multi_sink->initialize())
            {
                return (nullptr);
            }
            return (multi_sink);
        }

        /// Initialize included sinks.
        explicit MultiSink(std::vector<std::shared_ptr<Sink>> sinks);
        ~MultiSink() override;

        bool initialize() override;

        void assign(
                const std::string &id,
                const ariles2::DefaultBase &source,
                const Source::Parameters &parameters = Source::Parameters()) override;

        void retract(const std::string &id, const ariles2::DefaultBase &source) override;

        void write(const std::string &id, const ariles2::DefaultBase &source, const uint64_t timestamp = 0) override;

        void flush() override;

    private:
        class Implementation;
        std::unique_ptr<Implementation> pimpl_;
    };
}  // namespace intrometry
