using System.Reflection;
using System.Text;
using Morfo.Collections;
using Morfo.Combinatorics;
using Morfo.IO;
using Morfo.Math;
using Morfo.Nullish;
using Morfo.Search;
using Morfo.Strings;
using Xunit;

namespace Morfo.Tests;

/// The port's public surface, held against this list: a new or changed signature is seen here first.
public class SurfaceTests
{
    private static readonly Assembly[] Assemblies =
    [
        typeof(Counter).Assembly,
        typeof(CombinationsExtensions).Assembly,
        typeof(Reader).Assembly,
        typeof(GcdExtensions).Assembly,
        typeof(Coalesce).Assembly,
        typeof(LowerBoundExtensions).Assembly,
        typeof(RepeatExtensions).Assembly,
    ];

    private static string Render(Type type)
    {
        if (type.IsGenericParameter)
        {
            return type.Name;
        }

        if (type.IsArray)
        {
            return Render(type.GetElementType()!) + "[]";
        }

        if (type.IsByRef)
        {
            return Render(type.GetElementType()!) + "&";
        }

        if (!type.IsGenericType)
        {
            return type.FullName!;
        }

        string name = type.GetGenericTypeDefinition().FullName!;
        return name[..name.IndexOf('`')] + "<" + string.Join(",", type.GetGenericArguments().Select(Render)) + ">";
    }

    private static string Render(MethodInfo method)
    {
        var text = new StringBuilder(method.DeclaringType!.FullName).Append('.').Append(method.Name);
        if (method.IsGenericMethod)
        {
            text.Append('<').AppendJoin(",", method.GetGenericArguments().Select(a => a.Name)).Append('>');
        }

        text.Append('(').AppendJoin(",", method.GetParameters().Select(p => Render(p.ParameterType))).Append(')');
        return Render(method.ReturnType) + " " + text;
    }

    private static List<string> Actual() =>
        Assemblies
            .SelectMany(a => a.GetExportedTypes())
            .SelectMany(t => t.GetMethods(BindingFlags.Public | BindingFlags.Static | BindingFlags.Instance | BindingFlags.DeclaredOnly))
            .Select(Render)
            .Order(StringComparer.Ordinal)
            .ToList();

    private static readonly string[] Expected = ListedSurface.Signatures;

    [Fact]
    public void ThePublicSurfaceIsExactlyTheListedSignatures() =>
        Assert.Equal(Expected, Actual());

    [Fact]
    public void ThereAre60SignaturesOf33Functions()
    {
        Assert.Equal(60, Expected.Length);
        int functions = Expected
            .Select(s => s[(s.IndexOf(' ') + 1)..])
            .Select(s => s[..s.IndexOf('(')])
            .Select(s => s.Split('<')[0])
            .Distinct()
            .Count();
        Assert.Equal(33, functions);
    }

    [Fact]
    public void EveryPublicTypeIsAStaticClass()
    {
        foreach (Type type in Assemblies.SelectMany(a => a.GetExportedTypes()))
        {
            Assert.True(type.IsAbstract && type.IsSealed, type.FullName);
        }
    }
}
