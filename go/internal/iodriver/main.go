// Command iodriver runs the operations of a fixture (tests/shared/io_fixtures.py)
// through morfo's readers.
package main

import (
	"fmt"
	"os"
	"strconv"
	"strings"

	"github.com/fernandozuher/morfo/go/morfoio"
)

func quoted(s string) string {
	var out strings.Builder
	out.WriteByte('"')
	for i := 0; i < len(s); i++ {
		c := s[i]
		if strings.IndexByte("%\",[]{}:", c) >= 0 || c < 0x20 || c == 0x7F {
			fmt.Fprintf(&out, "%%%02X", c)
		} else {
			out.WriteByte(c)
		}
	}
	out.WriteByte('"')
	return out.String()
}

func ints(v []int32) string {
	parts := make([]string, len(v))
	for i, x := range v {
		parts[i] = strconv.FormatInt(int64(x), 10)
	}
	return "[" + strings.Join(parts, ",") + "]"
}

func run(op string) {
	switch {
	case op == "int":
		fmt.Println(morfoio.Read[int32]())
	case op == "long":
		fmt.Println(morfoio.Read[int64]())
	case op == "float":
		fmt.Println("~" + strconv.FormatFloat(morfoio.Read[float64](), 'g', -1, 64))
	case op == "str":
		fmt.Println(quoted(morfoio.Read[string]()))
	case strings.HasPrefix(op, "ints:"):
		n, _ := strconv.Atoi(op[5:])
		fmt.Println(ints(morfoio.ReadN[int32](n)))
	case op == "ln_ints":
		fmt.Println(ints(morfoio.ReadLn[int32]()))
	case op == "ln_strs":
		values := morfoio.ReadLn[string]()
		parts := make([]string, len(values))
		for i, x := range values {
			parts[i] = quoted(x)
		}
		fmt.Println("[" + strings.Join(parts, ",") + "]")
	case op == "skip":
		morfoio.SkipInput()
	case strings.HasPrefix(op, "skip_n:"):
		n, _ := strconv.Atoi(op[7:])
		morfoio.SkipInputN(n)
	case op == "skip_ln":
		morfoio.SkipInputLn()
	}
}

func main() {
	defer func() {
		if recover() != nil {
			fmt.Println("!")
		}
	}()
	for _, op := range os.Args[1:] {
		run(op)
	}
}
