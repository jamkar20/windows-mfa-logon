namespace Shared.OTP;

public static class TotpValidator
{
    public static bool ValidateTotp(
        byte[] secret,
        string userCode,
        int period = 30,
        int allowedDrift = 1)
    {
        if (!int.TryParse(userCode, out var code))
            return false;

        long timestep = DateTimeOffset.UtcNow.ToUnixTimeSeconds() / period;

        for (int i = -allowedDrift; i <= allowedDrift; i++)
        {
            int totp = TotpGenerator.GenerateTotp(secret, timestep + i);
            if (totp == code)
                return true;
        }

        return false;
    }
}
