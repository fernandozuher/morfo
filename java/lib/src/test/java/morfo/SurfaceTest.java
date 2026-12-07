package morfo;

import static org.junit.jupiter.api.Assertions.assertEquals;

import java.lang.reflect.Method;
import java.lang.reflect.Modifier;
import java.util.List;
import java.util.Set;
import java.util.TreeSet;
import morfo.collections.Counter;
import morfo.collections.Elements;
import morfo.collections.ReduceMany;
import morfo.collections.Sequences;
import morfo.combinatorics.Combinatorics;
import morfo.io.Reader;
import morfo.io.Writer;
import morfo.math.Bits;
import morfo.math.Gcd;
import morfo.math.Lcm;
import morfo.math.MinMax;
import morfo.math.Modular;
import morfo.math.Saturating;
import morfo.math.Sum;
import morfo.nullish.OrIfFalsy;
import morfo.nullish.OrIfNull;
import morfo.search.Search;
import morfo.sets.Sets;
import morfo.strings.Strings;
import org.junit.jupiter.api.Test;

/** The port's public surface, held against this list: a new or changed signature is seen here first. */
class SurfaceTest {

    private static final List<Class<?>> PUBLIC_CLASSES = List.of(
            Counter.class, Elements.class, ReduceMany.class, Sequences.class,
            Combinatorics.class, Reader.class, Writer.class, Bits.class, Gcd.class, Lcm.class,
            MinMax.class, Modular.class, Saturating.class, Sum.class,
            OrIfFalsy.class, OrIfNull.class, Search.class, Sets.class, Strings.class);

    private static final Set<String> EXPECTED = Set.of(
            "<T extends java.lang.Comparable<? super T>> T morfo.collections.Sequences.nthElement(java.util.List<T>,int)",
            "<T extends java.lang.Comparable<? super T>> boolean morfo.collections.Sequences.isSorted(T[])",
            "<T extends java.lang.Comparable<? super T>> boolean morfo.collections.Sequences.isSorted(java.lang.Iterable<? extends T>)",
            "<T extends java.lang.Comparable<? super T>> boolean morfo.combinatorics.Combinatorics.nextPermutation(java.util.List<T>)",
            "<T extends java.lang.Comparable<? super T>> boolean morfo.combinatorics.Combinatorics.prevPermutation(java.util.List<T>)",
            "<T extends java.lang.Comparable<? super T>> int morfo.search.Search.lowerBound(T[],T)",
            "<T extends java.lang.Comparable<? super T>> int morfo.search.Search.lowerBound(java.util.List<? extends T>,T)",
            "<T extends java.lang.Comparable<? super T>> int morfo.search.Search.upperBound(T[],T)",
            "<T extends java.lang.Comparable<? super T>> int morfo.search.Search.upperBound(java.util.List<? extends T>,T)",
            "<T extends java.lang.Comparable<? super T>> java.util.List<T> morfo.collections.Sequences.largest(java.util.List<? extends T>,int)",
            "<T extends java.lang.Comparable<? super T>> java.util.List<T> morfo.collections.Sequences.merge(java.util.List<? extends T>,java.util.List<? extends T>)",
            "<T extends java.lang.Comparable<? super T>> java.util.List<T> morfo.collections.Sequences.smallest(java.util.List<? extends T>,int)",
            "<T extends java.lang.Comparable<? super T>> morfo.math.MinMax$Pair<T> morfo.math.MinMax.of(java.lang.Iterable<? extends T>)",
            "<T,A,B,C,D,E,F,G,H> morfo.collections.Reduced8<A, B, C, D, E, F, G, H> morfo.collections.ReduceMany.of(java.util.stream.Stream<T>,java.util.function.BiFunction<A, T, A>,A,java.util.function.BiFunction<B, T, B>,B,java.util.function.BiFunction<C, T, C>,C,java.util.function.BiFunction<D, T, D>,D,java.util.function.BiFunction<E, T, E>,E,java.util.function.BiFunction<F, T, F>,F,java.util.function.BiFunction<G, T, G>,G,java.util.function.BiFunction<H, T, H>,H)",
            "<T,A,B,C,D,E,F,G> morfo.collections.Reduced7<A, B, C, D, E, F, G> morfo.collections.ReduceMany.of(java.util.stream.Stream<T>,java.util.function.BiFunction<A, T, A>,A,java.util.function.BiFunction<B, T, B>,B,java.util.function.BiFunction<C, T, C>,C,java.util.function.BiFunction<D, T, D>,D,java.util.function.BiFunction<E, T, E>,E,java.util.function.BiFunction<F, T, F>,F,java.util.function.BiFunction<G, T, G>,G)",
            "<T,A,B,C,D,E,F> morfo.collections.Reduced6<A, B, C, D, E, F> morfo.collections.ReduceMany.of(java.util.stream.Stream<T>,java.util.function.BiFunction<A, T, A>,A,java.util.function.BiFunction<B, T, B>,B,java.util.function.BiFunction<C, T, C>,C,java.util.function.BiFunction<D, T, D>,D,java.util.function.BiFunction<E, T, E>,E,java.util.function.BiFunction<F, T, F>,F)",
            "<T,A,B,C,D,E> morfo.collections.Reduced5<A, B, C, D, E> morfo.collections.ReduceMany.of(java.util.stream.Stream<T>,java.util.function.BiFunction<A, T, A>,A,java.util.function.BiFunction<B, T, B>,B,java.util.function.BiFunction<C, T, C>,C,java.util.function.BiFunction<D, T, D>,D,java.util.function.BiFunction<E, T, E>,E)",
            "<T,A,B,C,D> morfo.collections.Reduced4<A, B, C, D> morfo.collections.ReduceMany.of(java.util.stream.Stream<T>,java.util.function.BiFunction<A, T, A>,A,java.util.function.BiFunction<B, T, B>,B,java.util.function.BiFunction<C, T, C>,C,java.util.function.BiFunction<D, T, D>,D)",
            "<T,A,B,C> morfo.collections.Reduced3<A, B, C> morfo.collections.ReduceMany.of(java.util.stream.Stream<T>,java.util.function.BiFunction<A, T, A>,A,java.util.function.BiFunction<B, T, B>,B,java.util.function.BiFunction<C, T, C>,C)",
            "<T,A,B> morfo.collections.Reduced2<A, B> morfo.collections.ReduceMany.of(java.util.stream.Stream<T>,java.util.function.BiFunction<A, T, A>,A,java.util.function.BiFunction<B, T, B>,B)",
            "<T,C extends java.util.Collection<T>> C morfo.io.Reader.read(int,java.util.function.Function<java.lang.String, T>,java.util.function.Supplier<C>)",
            "<T,C extends java.util.Collection<T>> C morfo.io.Reader.readLn(java.util.function.Function<java.lang.String, T>,java.util.function.Supplier<C>)",
            "<T,K> java.util.List<T> morfo.collections.Sequences.uniqueBy(java.lang.Iterable<? extends T>,java.util.function.Function<? super T, ? extends K>)",
            "<T> T morfo.collections.Elements.at(T[],int)",
            "<T> T morfo.collections.Elements.at(java.util.List<T>,int)",
            "<T> T morfo.io.Reader.read(java.util.function.Function<java.lang.String, T>)",
            "<T> T morfo.nullish.OrIfFalsy.orIfFalsy(T...)",
            "<T> T morfo.nullish.OrIfNull.orIfNull(T...)",
            "<T> boolean morfo.collections.Sequences.isSorted(T[],java.util.Comparator<? super T>)",
            "<T> boolean morfo.collections.Sequences.isSorted(java.lang.Iterable<? extends T>,java.util.Comparator<? super T>)",
            "<T> java.util.List<T> morfo.collections.Sequences.sample(java.util.List<? extends T>,int)",
            "<T> java.util.List<T> morfo.io.Reader.read(int,java.util.function.Function<java.lang.String, T>)",
            "<T> java.util.List<java.util.List<T>> morfo.collections.Sequences.chunkBy(java.lang.Iterable<? extends T>,java.util.function.BiPredicate<? super T, ? super T>)",
            "<T> java.util.List<morfo.collections.Sequences$Pair<T>> morfo.collections.Sequences.zipLongest(java.lang.Iterable<? extends T>,java.lang.Iterable<? extends T>,T)",
            "<T> java.util.Map<T, java.lang.Integer> morfo.collections.Counter.of(java.lang.Iterable<T>)",
            "<T> java.util.Set<T> morfo.sets.Sets.symmetricDifference(java.util.Set<? extends T>,java.util.Set<? extends T>)",
            "<T> java.util.stream.Stream<java.util.List<T>> morfo.combinatorics.Combinatorics.combinations(java.util.List<? extends T>,int)",
            "<T> java.util.stream.Stream<java.util.List<T>> morfo.combinatorics.Combinatorics.permutations(java.util.List<? extends T>)",
            "<T> java.util.stream.Stream<java.util.List<T>> morfo.combinatorics.Combinatorics.permutations(java.util.List<? extends T>,int)",
            "<T> void morfo.io.Writer.print(java.util.Collection<T>)",
            "<T> void morfo.io.Writer.print(java.util.Collection<T>,java.lang.String)",
            "<T> void morfo.io.Writer.println(java.lang.Iterable<T>)",
            "boolean morfo.collections.Elements.at(boolean[],int)",
            "boolean morfo.collections.Sequences.isSorted(double[])",
            "boolean morfo.collections.Sequences.isSorted(int[])",
            "boolean morfo.collections.Sequences.isSorted(long[])",
            "boolean[] morfo.io.Reader.readLnBooleans()",
            "byte morfo.collections.Elements.at(byte[],int)",
            "byte[] morfo.io.Reader.readLnBytes()",
            "char morfo.collections.Elements.at(char[],int)",
            "char[] morfo.io.Reader.readLnChars()",
            "double morfo.collections.Elements.at(double[],int)",
            "double morfo.collections.Sequences.nthElement(double[],int)",
            "double morfo.math.Sum.ofDoubles(double[])",
            "double morfo.math.Sum.ofDoubles(java.lang.Iterable<java.lang.Double>)",
            "double[] morfo.collections.Sequences.largest(double[],int)",
            "double[] morfo.collections.Sequences.merge(double[],double[])",
            "double[] morfo.collections.Sequences.smallest(double[],int)",
            "double[] morfo.io.Reader.readLnDoubles()",
            "float morfo.collections.Elements.at(float[],int)",
            "float morfo.math.Sum.ofFloats(float[])",
            "float morfo.math.Sum.ofFloats(java.lang.Iterable<java.lang.Float>)",
            "float[] morfo.io.Reader.readLnFloats()",
            "int morfo.collections.Elements.at(int[],int)",
            "int morfo.collections.Sequences.nthElement(int[],int)",
            "int morfo.math.Bits.width(int)",
            "int morfo.math.Bits.width(long)",
            "int morfo.math.Gcd.ofInts(int[])",
            "int morfo.math.Gcd.ofInts(java.lang.Iterable<java.lang.Integer>)",
            "int morfo.math.Lcm.ofInts(int[])",
            "int morfo.math.Lcm.ofInts(java.lang.Iterable<java.lang.Integer>)",
            "int morfo.math.Modular.pow(int,int,int)",
            "int morfo.math.Saturating.add(int,int)",
            "int morfo.math.Saturating.sub(int,int)",
            "int morfo.math.Sum.ofInts(int[])",
            "int morfo.math.Sum.ofInts(java.lang.Iterable<java.lang.Integer>)",
            "int morfo.search.Search.lowerBound(double[],double)",
            "int morfo.search.Search.lowerBound(int[],int)",
            "int morfo.search.Search.lowerBound(long[],long)",
            "int morfo.search.Search.upperBound(double[],double)",
            "int morfo.search.Search.upperBound(int[],int)",
            "int morfo.search.Search.upperBound(long[],long)",
            "int morfo.strings.Strings.countSubstring(java.lang.String,java.lang.String)",
            "int[] morfo.collections.Sequences.largest(int[],int)",
            "int[] morfo.collections.Sequences.merge(int[],int[])",
            "int[] morfo.collections.Sequences.smallest(int[],int)",
            "int[] morfo.io.Reader.readLnInts()",
            "java.lang.String morfo.strings.Strings.withCharAt(java.lang.String,int,char)",
            "java.lang.String[] morfo.io.Reader.readLnStrings()",
            "long morfo.collections.Elements.at(long[],int)",
            "long morfo.collections.Sequences.nthElement(long[],int)",
            "long morfo.math.Gcd.ofLongs(java.lang.Iterable<java.lang.Long>)",
            "long morfo.math.Gcd.ofLongs(long[])",
            "long morfo.math.Lcm.ofLongs(java.lang.Iterable<java.lang.Long>)",
            "long morfo.math.Lcm.ofLongs(long[])",
            "long morfo.math.Modular.pow(long,long,long)",
            "long morfo.math.Saturating.add(long,long)",
            "long morfo.math.Saturating.sub(long,long)",
            "long morfo.math.Sum.ofLongs(java.lang.Iterable<java.lang.Long>)",
            "long morfo.math.Sum.ofLongs(long[])",
            "long[] morfo.collections.Sequences.largest(long[],int)",
            "long[] morfo.collections.Sequences.merge(long[],long[])",
            "long[] morfo.collections.Sequences.smallest(long[],int)",
            "long[] morfo.io.Reader.readLnLongs()",
            "morfo.math.MinMax$DoublePair morfo.math.MinMax.of(double[])",
            "morfo.math.MinMax$IntPair morfo.math.MinMax.of(int[])",
            "morfo.math.MinMax$LongPair morfo.math.MinMax.of(long[])",
            "short morfo.collections.Elements.at(short[],int)",
            "short[] morfo.io.Reader.readLnShorts()",
            "void morfo.io.Reader.skipInput()",
            "void morfo.io.Reader.skipInput(int)",
            "void morfo.io.Reader.skipInputLn()",
            "void morfo.io.Writer.print(double[])",
            "void morfo.io.Writer.print(double[],java.lang.String)",
            "void morfo.io.Writer.print(float[])",
            "void morfo.io.Writer.print(float[],java.lang.String)",
            "void morfo.io.Writer.print(int[])",
            "void morfo.io.Writer.print(int[],java.lang.String)",
            "void morfo.io.Writer.print(long[])",
            "void morfo.io.Writer.print(long[],java.lang.String)",
            "void morfo.io.Writer.println(double[])",
            "void morfo.io.Writer.println(float[])",
            "void morfo.io.Writer.println(int[])",
            "void morfo.io.Writer.println(long[])");

    @Test
    void theSurfaceIsTheListed124Signatures() {
        Set<String> actual = new TreeSet<>();
        for (Class<?> type : PUBLIC_CLASSES) {
            for (Method m : type.getDeclaredMethods()) {
                if (Modifier.isPublic(m.getModifiers())) {
                    actual.add(m.toGenericString().replace("public static ", ""));
                }
            }
        }
        assertEquals(new TreeSet<>(EXPECTED), actual);
        assertEquals(124, EXPECTED.size());
    }
}
