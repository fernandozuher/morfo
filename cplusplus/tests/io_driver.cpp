// Runs the operations of a fixture (tests/shared/io_fixtures.py) through morfo's readers.
import std;
import morfo;

static std::string escaped(std::string_view s)
{
    std::string out = "\"";
    for (char ch : s) {
        const auto c = static_cast<unsigned char>(ch);
        if (std::string_view{"%\",[]{}:"}.contains(ch) || c < 0x20 || c == 0x7F) {
            out += std::format("%{:02X}", c);
        } else {
            out.push_back(ch);
        }
    }
    return out + '"';
}

int main(int argc, char** argv)
{
    for (int i = 1; i < argc; ++i) {
        const std::string_view op{argv[i]};
        try {
            if (op == "int") {
                std::println("{}", morfo::read<int>());
            } else if (op == "long") {
                std::println("{}", morfo::read<long long>());
            } else if (op == "float") {
                std::println("~{}", morfo::read<double>());
            } else if (op == "str") {
                std::println("{}", escaped(morfo::read<std::string>()));
            } else if (op.starts_with("ints:")) {
                const auto values = morfo::read<std::vector<int>>(std::stoul(std::string{op.substr(5)}));
                std::println("[{}]", std::views::transform(values, [](int x) { return std::to_string(x); }) | std::views::join_with(',') | std::ranges::to<std::string>());
            } else if (op == "ln_ints") {
                const auto values = morfo::readln<std::vector<int>>();
                std::println("[{}]", std::views::transform(values, [](int x) { return std::to_string(x); }) | std::views::join_with(',') | std::ranges::to<std::string>());
            } else if (op == "ln_strs") {
                const auto values = morfo::readln<std::vector<std::string>>();
                std::println("[{}]", std::views::transform(values, escaped) | std::views::join_with(',') | std::ranges::to<std::string>());
            } else if (op == "skip") {
                morfo::skip_input();
            } else if (op.starts_with("skip_n:")) {
                morfo::skip_input(std::stoul(std::string{op.substr(7)}));
            } else if (op == "skip_ln") {
                morfo::skip_input_ln();
            }
        } catch (const std::exception&) {
            std::println("!");
            return 0;
        }
    }
    return 0;
}
