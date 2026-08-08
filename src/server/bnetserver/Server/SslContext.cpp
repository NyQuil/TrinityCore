/*
 * Copyright (C) 2008-2016 TrinityCore <http://www.trinitycore.org/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "SslContext.h"
#include "Log.h"
#include "Config.h"
#include "SHA256.h"
#include "Util.h"
#include <fstream>
#include <sstream>

namespace
{
    // SHA256 of the self signed private key shipped with the source tree - it is public knowledge and provides no confidentiality
    char const* const ShippedPrivateKeyDigest = "D4265CC5D86212DE7605FEA6A860AF82E4D1C84EEDDA97908D7C0CEB8EE5E394";

    bool IsShippedPrivateKey(std::string const& privateKeyFile)
    {
        std::ifstream file(privateKeyFile.c_str(), std::ios::binary);
        if (!file)
            return false;

        std::ostringstream contents;
        contents << file.rdbuf();
        std::string data = contents.str();

        SHA256Hash sha;
        sha.UpdateData(reinterpret_cast<uint8 const*>(data.c_str()), int(data.length()));
        sha.Finalize();

        return ByteArrayToHexStr(sha.GetDigest(), sha.GetLength()) == ShippedPrivateKeyDigest;
    }
}

bool Battlenet::SslContext::Initialize()
{
    boost::system::error_code err;

#define LOAD_CHECK(fn) do { fn; \
    if (err) \
    { \
        TC_LOG_ERROR("server.ssl", #fn " failed: %s", err.message().c_str()); \
        return false; \
    } } while (0)

    std::string certificateChainFile = sConfigMgr->GetStringDefault("CertificatesFile", "./bnetserver.cert.pem");
    std::string privateKeyFile = sConfigMgr->GetStringDefault("PrivateKeyFile", "./bnetserver.key.pem");

    LOAD_CHECK(instance().set_options(boost::asio::ssl::context::no_sslv2 | boost::asio::ssl::context::no_sslv3, err));
    LOAD_CHECK(instance().use_certificate_chain_file(certificateChainFile, err));
    LOAD_CHECK(instance().use_private_key_file(privateKeyFile, boost::asio::ssl::context::pem, err));

#undef LOAD_CHECK

    if (IsShippedPrivateKey(privateKeyFile))
        TC_LOG_WARN("server.ssl", "PrivateKeyFile %s is the key distributed with the TrinityCore sources - it is public and anyone can decrypt login traffic "
            "(account names, password hashes and login tickets) sent to this server. Generate your own certificate and key pair.", privateKeyFile.c_str());

    return true;
}

boost::asio::ssl::context& Battlenet::SslContext::instance()
{
    static boost::asio::ssl::context context(boost::asio::ssl::context::sslv23);
    return context;
}
