package morfo;

import static org.junit.jupiter.api.Assertions.assertEquals;

import morfo.math.Gcd;
import org.junit.jupiter.api.Test;

class SmokeTest {

    @Test
    void gcdOfTwoNumbers() {
        assertEquals(6, Gcd.ofInts(new int[] {12, 18}));
    }
}
