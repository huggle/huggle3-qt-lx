Unit tests
===========

This folder contains unit test for Huggle, it is using QTest library.

Basically the unit test contains of extra project that uses the source code in root

How to build it
================

Just cd the folder test and execute qmake and make


How to execute it
==================

Run tst_testmain and wait for results


To build the tests in debug mode with address and undefined behaviour sanitizers and run them, use
`.github/scripts/test-sanitizers.sh <path to Qt 6>` from the root of repository


This folder is only for developers, if you are regular huggle user you don't need to use it

Continuous integration [![Build](https://github.com/huggle/huggle3-qt-lx/actions/workflows/huggle.yml/badge.svg?branch=master)](https://github.com/huggle/huggle3-qt-lx/actions/workflows/huggle.yml)
======================

GitHub Actions automatically runs the build for pushes and pull requests.
