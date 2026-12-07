using Morfo.Nullish;
using Xunit;

namespace Morfo.Tests;

public class SmokeTests
{
    [Fact]
    public void OrIfNullFallsBackOnNull()
    {
        string? missing = null;
        Assert.Equal("fallback", Coalesce.OrIfNull(missing, "fallback"));
    }
}
