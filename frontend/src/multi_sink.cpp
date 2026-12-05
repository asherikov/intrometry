/**
    @file
    @author  Alexander Sherikov
    @copyright 2026 Alexander Sherikov. Licensed under the Apache License,
    Version 2.0. (see LICENSE or http://www.apache.org/licenses/LICENSE-2.0)

    @brief Multi sink implementation.
*/

#include <utility>

#include <intrometry/multi_sink.h>


namespace intrometry
{
    class MultiSink::Implementation
    {
    public:
        std::vector<std::shared_ptr<Sink>> sinks_;

    public:
        explicit Implementation(std::vector<std::shared_ptr<Sink>> sinks) : sinks_(std::move(sinks))
        {
        }

        bool initialize()
        {
            bool result = true;
            for (const std::shared_ptr<Sink> &sink : sinks_)
            {
                if (not sink->initialize())
                {
                    result = false;
                }
            }
            return (result);
        }

        void assign(
                const std::string &id,
                const ariles2::DefaultBase &source,
                const Source::Parameters &parameters)
        {
            forEach([&id, &source, &parameters](Sink &sink) { sink.assign(id, source, parameters); });
        }

        void retract(const std::string &id, const ariles2::DefaultBase &source)
        {
            forEach([&id, &source](Sink &sink) { sink.retract(id, source); });
        }

        void write(const std::string &id, const ariles2::DefaultBase &source, const uint64_t timestamp)
        {
            forEach([&id, &source, timestamp](Sink &sink) { sink.write(id, source, timestamp); });
        }

        void flush()
        {
            forEach([](Sink &sink) { sink.flush(); });
        }

    private:
        template <class t_Functor>
        void forEach(t_Functor functor)
        {
            for (const std::shared_ptr<Sink> &sink : sinks_)
            {
                functor(*sink);
            }
        }
    };


    MultiSink::MultiSink(std::vector<std::shared_ptr<Sink>> sinks)
      : pimpl_(std::make_unique<Implementation>(std::move(sinks)))
    {
    }

    MultiSink::~MultiSink() = default;

    bool MultiSink::initialize()
    {
        return (pimpl_->initialize());
    }

    void MultiSink::assign(
            const std::string &id,
            const ariles2::DefaultBase &source,
            const Source::Parameters &parameters)
    {
        pimpl_->assign(id, source, parameters);
    }

    void MultiSink::retract(const std::string &id, const ariles2::DefaultBase &source)
    {
        pimpl_->retract(id, source);
    }

    void MultiSink::write(const std::string &id, const ariles2::DefaultBase &source, const uint64_t timestamp)
    {
        pimpl_->write(id, source, timestamp);
    }

    void MultiSink::flush()
    {
        pimpl_->flush();
    }
}  // namespace intrometry
