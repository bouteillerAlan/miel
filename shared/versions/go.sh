if [ -f go.mod ]; then
  go_output=$(version go version)
  go_output=${go_output#go version }
  add '' "${go_output%% *}"
fi
