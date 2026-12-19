# updateconf: Updates simple configuration files

For configuration files with a simple syntax supporting only (global)
single-line variables assigned with `=` and line comments with either `#` or
`"`, this tool can automatically generate a new config file from a new sample
config file and your old config file.

This works by collecting all the configured variables from your old config
file, and then looking for their location in the new sample file. Both
commented and uncommented occurances in the sample file are considered for
this. The last matching line found is picked, but uncommented occurences
always win over commented ones.

The tool then prints the result to standard output, with your original
variables replacing the matching lines of the new sample config file.

Finally, variables not found in the new sample config file are reported to
standard error.

## Usage

    ./updateconf <new_sample_config> <old_config> > <new_config>


