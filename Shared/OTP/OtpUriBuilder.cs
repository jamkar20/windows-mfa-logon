namespace Shared.OTP;

public static class OtpUriBuilder
{
    public static string BuildTotpUri(
        string issuer,
        string accountName,
        string base32Secret,
        int digits = 6,
        int period = 30)
    {
        return
            $"otpauth://totp/{Uri.EscapeDataString(issuer)}:{Uri.EscapeDataString(accountName)}" +
            $"?secret={base32Secret}" +
            $"&issuer={Uri.EscapeDataString(issuer)}" +
            $"&digits={digits}" +
            $"&period={period}";
    }
}
