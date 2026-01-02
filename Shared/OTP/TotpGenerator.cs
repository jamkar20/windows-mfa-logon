using System.Net;
using System.Security.Cryptography;

namespace Shared.OTP;
public static class TotpGenerator
{
    public static int GenerateTotp(byte[] secret, long timestep)
    {
        var counter = BitConverter.GetBytes(IPAddress.HostToNetworkOrder(timestep));

        using var hmac = new HMACSHA1(secret);
        var hash = hmac.ComputeHash(counter);

        int offset = hash[^1] & 0x0F;
        int binary =
            ((hash[offset] & 0x7f) << 24) |
            ((hash[offset + 1] & 0xff) << 16) |
            ((hash[offset + 2] & 0xff) << 8) |
            (hash[offset + 3] & 0xff);

        return binary % 1_000_000;
    }

    public static int GenerateCurrentTotp(byte[] secret, int period = 30)
    {
        long timestep = DateTimeOffset.UtcNow.ToUnixTimeSeconds() / period;
        return GenerateTotp(secret, timestep);
    }
}