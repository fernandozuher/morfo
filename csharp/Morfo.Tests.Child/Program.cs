// Runs the operations named on its command line through morfo's Reader and Writer, one per
// argument. Each reading operation prints a line with what it got, or "!" and the exception's
// type, and the next operation still runs, so that one process covers a group of cases.
using System.Globalization;
using System.Numerics;
using System.Text;
using Morfo.IO;
using Morfo.Tests;

var invariant = CultureInfo.InvariantCulture;

// What Writer is given in the floating-point tests of WriterTests.
double[] floating = [1234567.0, 123456789.125, 0.1, 0.30000000000000004, 1.0 / 3.0, 2.0, -3.0, -0.0];
double[] exponents = [1e15, 1e21, 1e-5, 1e-7, 1.2e-10, -2.5e20];
double[] pastTwoToThe53 = [1e23, 123456789012345680000.0, double.MaxValue];
float[] floats = [0.1f, 16777216f, 2.5e-5f, 1e8f, float.MaxValue, float.Epsilon];
double[] notDigits = [double.NaN, double.PositiveInfinity, double.NegativeInfinity];
object?[] mixed = [1e16, 2.5e10f, -5, null, "x", 1234567.25m, new BigInteger(-7)];

string Show<T>(T value) => value switch
{
    null => "null",
    double d => d.ToString("R", invariant),
    float f => f.ToString("R", invariant),
    IFormattable x => x.ToString(null, invariant),
    _ => value.ToString()!,
};

string Join<T>(IEnumerable<T> values) => string.Join(",", values.Select(Show));
string Sorted<T>(IEnumerable<T> values) => Join(values.Order());

void Say(string line)
{
    Console.WriteLine(line);
    Console.Out.Flush();
}

void Bytes(Action read)
{
    long before = GC.GetAllocatedBytesForCurrentThread();
    read();
    Say((GC.GetAllocatedBytesForCurrentThread() - before).ToString(invariant));
}

void Scalar<T>() where T : IParsable<T> => Say(Show(Reader.Read<T>()));
void Many<T>(int n) where T : IParsable<T> => Say(Join(Reader.Read<T>(n)));
void Line<T>() where T : IParsable<T> => Say(Join(Reader.ReadLn<T>()));

static IEnumerable<int> LazyNumbers()
{
    Console.WriteLine("(made 1)");
    yield return 1;
    Console.WriteLine("(made 2)");
    yield return 2;
}

static IEnumerable<int> Failing()
{
    yield return 1;
    yield return 2;
    throw new InvalidOperationException("the source failed");
}

// Println of the first n integers, from a lazy sequence, through a Console.Out that counts what
// it is handed. Then a line with how many writes it took, and how many of them had happened
// before the sequence ended.
void Writes(int n)
{
    TextWriter console = Console.Out;
    var counting = new CountingWriter(console);
    int early = 0;
    IEnumerable<int> Numbers()
    {
        for (int i = 0; i < n; i++)
            yield return i;
        early = counting.Writes;
    }

    Console.SetOut(counting);
    try
    {
        Writer.Println(Numbers());
    }
    finally
    {
        Console.SetOut(console);
    }
    Say(string.Create(invariant, $"writes={counting.Writes} early={early}"));
}

void Tuple(int arity)
{
    string Pipe(params object?[] items) => string.Join("|", items.Select(Show));

    switch (arity)
    {
        case 2:
            {
                var (a, b) = Reader.Read<int, string>();
                Say(Pipe(a, b));
                break;
            }
        case 3:
            {
                var (a, b, c) = Reader.Read<int, string, long>();
                Say(Pipe(a, b, c));
                break;
            }
        case 4:
            {
                var (a, b, c, d) = Reader.Read<int, string, long, double>();
                Say(Pipe(a, b, c, d));
                break;
            }
        case 5:
            {
                var (a, b, c, d, e) = Reader.Read<int, string, long, double, bool>();
                Say(Pipe(a, b, c, d, e));
                break;
            }
        case 6:
            {
                var (a, b, c, d, e, f) = Reader.Read<int, string, long, double, bool, char>();
                Say(Pipe(a, b, c, d, e, f));
                break;
            }
        case 7:
            {
                var (a, b, c, d, e, f, g) = Reader.Read<int, string, long, double, bool, char, decimal>();
                Say(Pipe(a, b, c, d, e, f, g));
                break;
            }
        case 8:
            {
                var (a, b, c, d, e, f, g, h) = Reader.Read<int, string, long, double, bool, char, decimal, short>();
                Say(Pipe(a, b, c, d, e, f, g, h));
                break;
            }
        default:
            throw new ArgumentOutOfRangeException(nameof(arity));
    }
}

void Run(string op)
{
    string[] parts = op.Split(':', 2);
    string name = parts[0];
    string arg = parts.Length > 1 ? parts[1] : "";
    int Count() => int.Parse(arg, invariant);

    switch (name)
    {
        case "culture": CultureInfo.CurrentCulture = Cultures.Named(arg); break;

        case "int": Scalar<int>(); break;
        case "long": Scalar<long>(); break;
        case "short": Scalar<short>(); break;
        case "sbyte": Scalar<sbyte>(); break;
        case "byte": Scalar<byte>(); break;
        case "ushort": Scalar<ushort>(); break;
        case "uint": Scalar<uint>(); break;
        case "ulong": Scalar<ulong>(); break;
        case "float": Scalar<float>(); break;
        case "double": Scalar<double>(); break;
        case "decimal": Scalar<decimal>(); break;
        case "half": Scalar<Half>(); break;
        case "bool": Scalar<bool>(); break;
        case "char": Scalar<char>(); break;
        case "string": Scalar<string>(); break;
        case "bigint": Scalar<BigInteger>(); break;

        case "tuple": Tuple(Count()); break;

        case "n.int": Many<int>(Count()); break;
        case "n.long": Many<long>(Count()); break;
        case "n.double": Many<double>(Count()); break;
        case "n.string": Many<string>(Count()); break;

        case "c.list": Say(Join(Reader.Read<int, List<int>>(Count()))); break;
        case "c.set": Say(Sorted(Reader.Read<int, HashSet<int>>(Count()))); break;
        case "c.sorted": Say(Join(Reader.Read<string, SortedSet<string>>(Count()))); break;
        case "c.linked": Say(Join(Reader.Read<long, LinkedList<long>>(Count()))); break;

        case "ln.int": Line<int>(); break;
        case "ln.long": Line<long>(); break;
        case "ln.double": Line<double>(); break;
        case "ln.string": Line<string>(); break;
        case "ln.bool": Line<bool>(); break;

        case "lc.list": Say(Join(Reader.ReadLn<int, List<int>>())); break;
        case "lc.set": Say(Sorted(Reader.ReadLn<int, HashSet<int>>())); break;
        case "lc.sorted": Say(Join(Reader.ReadLn<string, SortedSet<string>>())); break;
        case "lc.linked": Say(Join(Reader.ReadLn<long, LinkedList<long>>())); break;

        case "skip":
            if (arg.Length == 0) Reader.SkipInput(); else Reader.SkipInput(Count());
            Say("skipped");
            break;
        case "skipln": Reader.SkipInputLn(); Say("skipped"); break;

        // The bytes a read allocates, not what it read.
        case "bytes.n.long": Bytes(() => Reader.Read<long>(Count())); break;
        case "bytes.n.string": Bytes(() => Reader.Read<string>(Count())); break;
        case "bytes.skip": Bytes(() => Reader.SkipInput(Count())); break;
        case "bytes.ln.long": Bytes(() => Reader.ReadLn<long>()); break;

        // The length of what a very long token or line came back as, not the text itself.
        case "len.string": Say(Reader.Read<string>().Length.ToString(invariant)); break;
        case "len.ln.int": Say(Reader.ReadLn<int>().Length.ToString(invariant)); break;

        case "p.ints": Writer.Print(new[] { 1, 2, 3 }); break;
        case "p.sep": Writer.Print(new[] { 1, 2, 3 }, arg); break;
        case "p.empty": Writer.Print(Array.Empty<int>()); break;
        case "p.strings": Writer.Print(new[] { "a", "b c", "é😀" }); break;
        case "p.nulls": Writer.Print(new string?[] { "a", null, "b" }); break;
        case "p.doubles": Writer.Print(new[] { 1.5, -0.25, 1234567.5 }); break;
        case "p.negative": Writer.Print(new[] { -5, 1234567 }); break;
        case "p.bools": Writer.Print(new[] { true, false }); break;
        case "p.floating": Writer.Print(floating); break;
        case "p.exponents": Writer.Print(exponents, ", "); break;
        case "p.past53": Writer.Print(pastTwoToThe53); break;
        case "p.floats": Writer.Print(floats); break;
        case "p.least": Writer.Print(new[] { double.Epsilon }); break;
        case "p.notdigits": Writer.Print(notDigits); break;
        case "p.mixed": Writer.Print(mixed); break;
        case "p.lazy": Writer.Print(LazyNumbers()); break;
        case "p.failing": Writer.Print(Failing()); break;

        case "l.ints": Writer.Println(new[] { 1, 2, 3 }); break;
        case "l.empty": Writer.Println(Array.Empty<int>()); break;
        case "l.strings": Writer.Println(new[] { "a", "b c", "é😀" }); break;
        case "l.nulls": Writer.Println(new string?[] { "a", null, "b" }); break;
        case "l.doubles": Writer.Println(new[] { 1.5, -0.25, 1234567.5 }); break;
        case "l.negative": Writer.Println(new[] { -5, 1234567 }); break;
        case "l.bools": Writer.Println(new[] { true, false }); break;
        case "l.floating": Writer.Println(floating); break;
        case "l.exponents": Writer.Println(exponents); break;
        case "l.floats": Writer.Println(floats); break;
        case "l.notdigits": Writer.Println(notDigits); break;
        case "l.mixed": Writer.Println(mixed); break;
        case "l.bits64": Writer.Println(Reader.Read<long>(Count()).Select(BitConverter.Int64BitsToDouble)); break;
        case "l.bits32": Writer.Println(Reader.Read<int>(Count()).Select(BitConverter.Int32BitsToSingle)); break;
        case "l.bits16": Writer.Println(Reader.Read<short>(Count()).Select(BitConverter.Int16BitsToHalf)); break;
        case "l.lazy": Writer.Println(LazyNumbers()); break;
        case "l.writes": Writes(Count()); break;
        case "l.failing": Writer.Println(Failing()); break;

        default: throw new ArgumentException("unknown operation " + op);
    }
}

Console.OutputEncoding = new UTF8Encoding(false);
foreach (string op in args)
{
    try
    {
        Run(op);
    }
    catch (Exception e)
    {
        Say("!" + e.GetType().Name);
    }
}

// Passes on what it is handed, and counts how many times it was handed something.
sealed class CountingWriter(TextWriter inner) : TextWriter
{
    public int Writes { get; private set; }

    public override Encoding Encoding => inner.Encoding;

    public override void Write(char value)
    {
        Writes++;
        inner.Write(value);
    }

    public override void Write(char[] buffer, int index, int count)
    {
        Writes++;
        inner.Write(buffer, index, count);
    }

    public override void Write(ReadOnlySpan<char> buffer)
    {
        Writes++;
        inner.Write(buffer);
    }

    public override void Write(string? value)
    {
        Writes++;
        inner.Write(value);
    }

    public override void WriteLine()
    {
        Writes++;
        inner.WriteLine();
    }

    public override void WriteLine(string? value)
    {
        Writes++;
        inner.WriteLine(value);
    }
}
