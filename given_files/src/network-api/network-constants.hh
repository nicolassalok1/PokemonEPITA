#pragma once

  /*************************/
  /* Network Configuration */
  /*     Do not modify!    */
  /*************************/

namespace network_api
{
  /**
  ** \brief Duration in seconds that a client has
  ** during the entire game to send moves
  */
  constexpr unsigned ktimeout_dur   = 180;

  /**
  ** \brief Maximum amount of data in bytes that
  ** can be received from a player in a move
  */
  constexpr unsigned kdata_max      = 2048;

  /**
  ** \brief Minimum amount of data in bytes that
  ** can be received as a player move
  */
  constexpr unsigned kdata_min      = 1;
}
