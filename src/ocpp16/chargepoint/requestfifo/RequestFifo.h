/*
Copyright (c) 2020 Cedric Jimenez
This file is part of OpenOCPP.

OpenOCPP is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 2.1 of the License, or
(at your option) any later version.

OpenOCPP is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with OpenOCPP. If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef OPENOCPP_REQUESTFIFO_H
#define OPENOCPP_REQUESTFIFO_H

#include "Database.h"
#include "IChargePointConfig.h"
#include "IRequestFifo.h"

#include <mutex>
#include <queue>

namespace ocpp
{
namespace chargepoint
{

/** @brief Handle in-order retransmission of request and persistency across reboots */
class RequestFifo : public ocpp::messages::IRequestFifo
{
  public:
    /** @brief Constructor */
    RequestFifo(const ocpp::config::IChargePointConfig& stack_config, ocpp::database::Database& database);

    /** @brief Destructor */
    virtual ~RequestFifo();

    /** @brief Initialize the database table */
    void initDatabaseTable();

    // IRequestFifo interface

    /** @copydoc void IRequestFifo::push(unsigned int, const std::string&, const rapidjson::Document&) const */
    void push(unsigned int connector_id, const std::string& action, const rapidjson::Document& payload) override;

    /** @copydoc bool IRequestFifo::front(unsigned int&, std::string&, const rapidjson::Document&) const */
    bool front(unsigned int& connector_id, std::string& action, rapidjson::Document& payload) override;

    /** @@copydoc void IRequestFifo::pop() */
    void pop() override;

    /** @copydoc size_t IRequestFifo::size() const */
    size_t size() const override;

    /** @copydoc bool IRequestFifo::empty() const */
    bool empty() const override { return (size() == 0); }

    /** @copydoc void IRequestFifo::registerListener(IListener*) const */
    void registerListener(IListener* listener) override { m_listener = listener; }

    // RequestFifo interface

    /** @brief Remove all the requests (e.g. they were queued for another Central System) */
    void clear();

  private:
    /** @brief FIFO entry */
    struct Entry
    {
        /** @brief Default constructor */
        Entry() : id(0), connector_id(0), action(), request() { }
        /** @brief Constructor */
        Entry(unsigned int _id, unsigned int _connector_id, std::string _action, std::string _request)
            : id(_id), connector_id(_connector_id), action(_action), request(_request)
        {
        }

        /** @brief Id */
        unsigned int id;
        /** @brief Id of the connector related to the request */
        unsigned int connector_id;
        /** @brief Action */
        std::string action;
        /** @brief Request */
        std::string request;
    };

    /** @brief Stack configuration */
    const ocpp::config::IChargePointConfig& m_stack_config;
    /** @brief Charge point's database */
    ocpp::database::Database& m_database;

    /** @brief Query to delete a request */
    std::unique_ptr<ocpp::database::Database::Query> m_delete_query;
    /** @brief Query to delete all the requests */
    std::unique_ptr<ocpp::database::Database::Query> m_clear_query;
    /** @brief Query to insert a request */
    std::unique_ptr<ocpp::database::Database::Query> m_insert_query;

    /** @brief Protect simultaneous access to FIFO */
    mutable std::mutex m_mutex;
    /** @brief FIFO */
    std::queue<Entry> m_fifo;
    /** @brief Current id of the request */
    unsigned int m_id;
    /** @brief Id of the request last returned by front() */
    unsigned int m_front_id;
    /** @brief A request has been returned by front() and not popped yet */
    bool m_front_pending;
    /** @brief The request last returned by front() has been dropped before being popped */
    bool m_front_dropped;
    /** @brief Number of requests dropped since the FIFO became full (logged once when it becomes full, then when it is no longer full) */
    size_t m_overflow_dropped;

    /** @brief Listener */
    IListener* m_listener;

    /** @brief Load requests from the database */
    void load();

    /** @brief Drop the oldest requests above the maximum number of entries, return the number of dropped requests */
    size_t dropOverflow();

    /** @brief Log the end of an overflow once the FIFO is no longer full (m_mutex held) */
    void endOverflow();
};

} // namespace chargepoint
} // namespace ocpp

#endif // OPENOCPP_REQUESTFIFO_H
