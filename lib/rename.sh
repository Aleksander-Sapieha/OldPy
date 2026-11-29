for file in lib/*.py.ogpy
do
  mv "$file" "${file%.py}.ogpy"
done