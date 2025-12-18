#pragma once

#include "client-network-api.hh"

#include <array>
#include <boost/asio.hpp>
#include <iostream>

#include "network-constants.hh"

/**
** \brief Implementation file for the client API
** Do not modify!
** You do not have to read or understand it.
*/

namespace network_api
{

  /* Namespace aliases */
  namespace asio = boost::asio;
  using boost::asio::ip::tcp;

  /* Implementation */
  class ClientNetworkAPI::Implementation
  {
  public:
     Implementation(const std::string& ip, const std::string& port)
       : socket_{ io_service_ }
     {
       tcp::resolver resolver { io_service_ };
       tcp::resolver::query query { ip, port };
       auto point = resolver.resolve(query);

       boost::asio::connect(socket_, point);
     }

     tcp::socket& socket_get()
     {
       return socket_;
     }

  private:
     asio::io_service io_service_;
     tcp::socket socket_;
  };
  /* *** */

  /*
   * Client API implementation
   */
  inline
  ClientNetworkAPI::ClientNetworkAPI(const std::string& ip,
                                     const std::string& port)
    : pimpl_(std::make_unique<Implementation>(ip, port))
  {}

  inline
  void
  ClientNetworkAPI::acknowledge(std::string login) const
  {
    asio::write(pimpl_->socket_get(), asio::buffer(std::move(login)));
  }

  static inline
  const std::string
  get_pokemons(std::string str, tcp::socket& socket)
  {
    std::array<char, kdata_max> data;
    auto buffer = asio::buffer(data);
    size_t length = socket.read_some(buffer);

    asio::write(socket, asio::buffer(str));

    std::cout << "got " << str << " pokemons"  << std::endl;

    return  { data.begin(), data.begin() + length };
  }

  inline
  const std::string
  ClientNetworkAPI::get_own_pokemons() const
  {
    return get_pokemons("OWN", pimpl_->socket_get());
  }

  inline
  const std::string
  ClientNetworkAPI::get_opponent_pokemons() const
  {
    return get_pokemons("OPPONENT", pimpl_->socket_get());
  }

  inline
  const std::string
  ClientNetworkAPI::get_opponent_attack() const
  {
    std::array<char, kdata_max> data;
    auto buffer = asio::buffer(data);
    size_t length = pimpl_->socket_get().read_some(buffer);

    return { data.begin(), data.begin() + length };
  }

  inline
  void
  ClientNetworkAPI::transfer_attack(const std::string& attack) const
  {
    asio::write(pimpl_->socket_get(), asio::buffer(attack));
  }
  /* *** */
}
