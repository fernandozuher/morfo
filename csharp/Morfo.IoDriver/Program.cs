// Runs the operations of a fixture (tests/shared/io_fixtures.py) through morfo's readers.
using System.Globalization;
using System.Text;
using Morfo.IO;

static string Quoted(string s)
{
    var sb = new StringBuilder("\"");
    foreach (var ch in s)
    {
        if ("%\",[]{}:".Contains(ch) || ch < 0x20 || ch == 0x7F)
        {
            sb.Append('%').Append(((int)ch).ToString("X2", CultureInfo.InvariantCulture));
        }
        else
        {
            sb.Append(ch);
        }
    }
    return sb.Append('"').ToString();
}

Console.OutputEncoding = new UTF8Encoding(false);
foreach (var op in args)
{
    try
    {
        switch (op)
        {
            case "int": Console.WriteLine(Reader.Read<int>()); break;
            case "long": Console.WriteLine(Reader.Read<long>()); break;
            case "float": Console.WriteLine("~" + Reader.Read<double>().ToString("R", CultureInfo.InvariantCulture)); break;
            case "str": Console.WriteLine(Quoted(Reader.Read<string>())); break;
            case "ln_ints": Console.WriteLine("[" + string.Join(",", Reader.ReadLn<int>()) + "]"); break;
            case "ln_strs": Console.WriteLine("[" + string.Join(",", Reader.ReadLn<string>().Select(Quoted)) + "]"); break;
            case "skip": Reader.SkipInput(); break;
            case "skip_ln": Reader.SkipInputLn(); break;
            default:
                if (op.StartsWith("ints:"))
                {
                    Console.WriteLine("[" + string.Join(",", Reader.Read<int>(int.Parse(op[5..]))) + "]");
                }
                else if (op.StartsWith("skip_n:"))
                {
                    Reader.SkipInput(int.Parse(op[7..]));
                }
                break;
        }
    }
    catch (Exception)
    {
        Console.WriteLine("!");
        return;
    }
    Console.Out.Flush();
}
