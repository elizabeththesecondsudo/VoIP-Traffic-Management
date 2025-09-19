#ifndef TYPEDEFS_H
#define TYPEDEFS_H

#include <boost/asio.hpp>
#include "RulesConfig.h"

namespace VTM
{
	namespace net = boost::asio;
	using udp = boost::asio::ip::udp;
	using SourceConfigPair = std::pair<Config::RulesManager::SourceConfig, Config::RulesManager::SourceConfig>;
}

#endif // !TYPEDEFS_H
