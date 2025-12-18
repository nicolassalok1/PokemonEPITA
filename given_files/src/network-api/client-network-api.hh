#pragma once

#include <memory>
#include <string>

namespace network_api
{

  class ClientNetworkAPI
  {
  public:
    /**
    ** \brief Constructor. Initializes connection with the server.
    **
    ** @param ip: The IP address of the server.
    ** @param port: The port of the server.
    */
    ClientNetworkAPI(const std::string& ip, const std::string& port);


    /**
    ** \brief Ack function. Sends the login to the server.
    **
    */
    void acknowledge(std::string login) const;


      /**
    ** \brief Ack function. Gets pokemons from the server
    **
    ** @return Player pokemons
    */
    const std::string get_own_pokemons() const;

    /**
    ** \brief Ack function. Sends the login to the server and gets the
    ** oppenent's pokemons
    **
    ** @return Oppenent pokemons
    */
    const std::string get_opponent_pokemons() const;

    /**
    ** \brief Gets the last opponent's attack id as a string from the server.
    **
    ** @return Oppenent attack
    */
    const std::string get_opponent_attack() const;

    /**
    ** \brief Sends a move as a string to the server
    **
    ** @param attack: the player's attack
    */
    void transfer_attack(const std::string& attack) const;

  private:
    /**
    ** Pimpl idiom
    ** You don't need to bother about the implementation
    */
    class Implementation;
    std::unique_ptr<Implementation> pimpl_;
  };
}

#include "client-network-api.hxx"
