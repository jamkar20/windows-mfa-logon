using System;
using System.Security.Cryptography;


namespace Shared.OTP;

public static class SecretProtector
{
    public static byte[] Protect(byte[] secret)
    {


        return ProtectedData.Protect(
            secret,
            null,
            DataProtectionScope.LocalMachine
        );
    }

    public static byte[] Unprotect(byte[] encrypted)
    {
        return ProtectedData.Unprotect(
            encrypted,
            null,
            DataProtectionScope.LocalMachine
        );
    }
}
