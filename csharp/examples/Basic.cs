// https://www.hackerrank.com/challenges/plus-minus/problem?isFullScreen=true

using System.Globalization;
using Morfo.IO;

Reader.SkipInputLn();
int[] arr = Reader.ReadLn<int>();
double[] ratios = PlusMinus(arr);
PrintRatios(ratios);

// n: length of arr
// T: O(n)
// S: O(1) extra space
double[] PlusMinus(int[] arr)
{
    int positive = 0;
    int negative = 0;
    int zero = 0;

    foreach (int number in arr)
        if (number > 0)
            positive++;
        else if (number < 0)
            negative++;
        else
            zero++;

    double n = arr.Length;
    return [positive / n, negative / n, zero / n];
}

// The invariant culture, so that the point is a point whatever the machine's language.
void PrintRatios(double[] ratios) =>
    Array.ForEach(ratios, ratio => Console.WriteLine(ratio.ToString("F6", CultureInfo.InvariantCulture)));
