/**
    @file
    @author  Alexander Sherikov
    @copyright 2026 Alexander Sherikov. Licensed under the Apache License,
    Version 2.0. (see LICENSE or http://www.apache.org/licenses/LICENSE-2.0)

    @brief Multi sink: several sinks treated as one.
*/

#pragma once

#include <memory>
#include <tuple>
#include <type_traits>
#include <utility>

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
     * @note Sink types are selected by the template arguments and combined
     * through the Sink interface.
     *
     * @tparam t_Sinks Sink types instantiated by the constructor.
     *
     * @ingroup API
     */
    template <class... t_Sinks>
    class MultiSink : public Sink
    {
    public:
        using Sink::assign;
        using Sink::retract;
        using Sink::write;

    public:
        /// Create a multi sink, one constructor argument per sink.
        /// @note The multi sink is not initialized; call initialize() before use.
        /// @tparam t_Args Constructor argument types, one per sink.
        template <
                class... t_Args,
                std::enable_if_t<
                        sizeof...(t_Args) != 1 or
                                not (std::is_same_v<std::decay_t<t_Args>, MultiSink> || ...),
                        int> = 0>
        explicit MultiSink(t_Args &&...args)
        {
            static_assert(
                    sizeof...(t_Sinks) == sizeof...(t_Args),
                    "intrometry::MultiSink requires exactly one argument per sink");
            sinks_ = std::tuple<std::shared_ptr<t_Sinks>...>{
                    std::make_shared<t_Sinks>(std::forward<t_Args>(args))...};
        }

        MultiSink(const MultiSink &) = default;
        MultiSink(MultiSink &&) = default;
        MultiSink &operator=(const MultiSink &) = default;
        MultiSink &operator=(MultiSink &&) = default;

        ~MultiSink() override = default;

        bool initialize() override
        {
            bool result = true;
            forEach([&result](Sink &sink)
            {
                if (not sink.initialize())
                {
                    result = false;
                }
            });
            return (result);
        }

        void assign(
                const std::string &id,
                const ariles2::DefaultBase &source,
                const Source::Parameters &parameters = Source::Parameters()) override
        {
            forEach([&id, &source, &parameters](Sink &sink) { sink.assign(id, source, parameters); });
        }

        void retract(const std::string &id, const ariles2::DefaultBase &source) override
        {
            forEach([&id, &source](Sink &sink) { sink.retract(id, source); });
        }

        void write(
                const std::string &id,
                const ariles2::DefaultBase &source,
                const uint64_t timestamp = 0,
                const bool skip_buffer = false) override
        {
            forEach([&id, &source, timestamp, skip_buffer](Sink &sink)
                    { sink.write(id, source, timestamp, skip_buffer); });
        }

        void flush() override
        {
            forEach([](Sink &sink) { sink.flush(); });
        }

    private:
        template <class t_Functor>
        void forEach(t_Functor functor)
        {
            std::apply(
                    [&functor](auto &...sinks)
                    {
                        ((void)functor(*sinks), ...);
                    },
                    sinks_);
        }

        std::tuple<std::shared_ptr<t_Sinks>...> sinks_;
    };
}  // namespace intrometry
