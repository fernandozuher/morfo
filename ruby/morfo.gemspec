require_relative "lib/morfo/version"

Gem::Specification.new do |spec|
  spec.name = "morfo"
  spec.version = Morfo::VERSION
  spec.summary = "Ergonomic competitive-programming input reading"
  spec.description = "Token-based stdin reading (read, readln, skip_input) plus " \
                     "reduce_many and the nullish coalescing helpers, in the same " \
                     "shape morfo gives its other nine language ports."
  spec.authors = ["Fernando Cavalcante"]
  spec.homepage = "https://github.com/fernandozuher/morfo"
  spec.license = "MIT"
  spec.required_ruby_version = ">= 4.0"

  spec.metadata = {
    "source_code_uri" => "https://github.com/fernandozuher/morfo/tree/main/ruby",
    "bug_tracker_uri" => "https://github.com/fernandozuher/morfo/issues",
    "rubygems_mfa_required" => "true"
  }

  # LICENSE and README.md are listed explicitly: the gem declares its licence above,
  # and Dir["lib/**/*.rb"] alone shipped no licence text with it.
  spec.files = Dir["lib/**/*.rb"] + ["LICENSE", "README.md"]
  spec.require_paths = ["lib"]

  # test/ stays out of spec.files: the suite is for the checkout, not the gem.
  # Minitest ships with Ruby 4.0 as a bundled gem, so `ruby -Ilib test/...`
  # runs with nothing installed; the dependency is declared for the day this
  # port grows a Gemfile.
  spec.add_development_dependency "minitest", "~> 6.0"
end
