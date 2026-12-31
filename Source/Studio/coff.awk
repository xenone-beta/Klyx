# Do not let PE common-symbol allocation discard GCC's alignment.
# Emit explicit padding before each uninitialized object in the BSS section.
$1==".comm" {
  if (split($2,x,",")!=3 || x[2] !~ /^[0-9]+$/ || x[3] !~ /^[0-9]+$/) exit 1
  n++
  label[n]=x[1]; size[n]=x[2]; align[n]=x[3]
  next
}
{print}
END {
  print ".bss"
  for(i=1;i<=n;i++){
    print ".balign " align[i]
    print label[i] ":"
    print ".zero " size[i]
  }
}
