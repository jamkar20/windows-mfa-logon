namespace Shared.Models;

public class User
{
    public required string Sid { get; init; }
    public required string Username { get; init; }

    public bool Enabled { get; set; }
    public DateTimeOffset EnrolledAt { get; init; }

}
