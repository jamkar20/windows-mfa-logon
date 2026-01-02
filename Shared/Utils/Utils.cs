using System.Security.Principal;

namespace Shared.Utils;

public static class Utils
{
    public static string ResolveUsernameFromSid(string sid)
    {
        var sidObj = new SecurityIdentifier(sid);
        return sidObj.Translate(typeof(NTAccount)).ToString();
    }
}
