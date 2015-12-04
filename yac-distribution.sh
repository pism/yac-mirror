#!/bin/bash

tag=v1.2.0

echo $tag

# we could also checkout from remote
git archive --format=zip -o yac-$tag.tgz --prefix=yac-$tag/ $tag

mv yac-$tag.tgz ..
cd ..

# unpack archive and clean it up

tar -xzf yac-$tag.tgz

cd yac-$tag

# a) clean up main directory

rm -f yac-distribution.sh

# b) clean up example directory

rm -f examples/*woa* examples/task_list.c *.sh

# c) process manual and clean up gui manual directory

cd gui/manual

make pdf

mv gui_manual_v1_2_0.pdf ..
cd ..

rm -r manual
mkdir manual
mv gui_manual_v1_2_0.pdf manual/.

cd ../..

# create an archive file for distributing

rm yac-$tag.tgz

tar -czf yac-$tag.tgz yac-$tag

