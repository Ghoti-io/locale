#!/usr/bin/env python3
# SPDX-License-Identifier: LGPL-3.0-only
#
# Copyright (C) 2026 Corey Pennycuff
#
# This file is part of Ghoti.io Locale.
#
# Ghoti.io Locale is free software: you can redistribute it and/or modify it
# under the terms of the GNU Lesser General Public License version 3 as
# published by the Free Software Foundation.
"""Take members out of a zip: extract.py <zip> <directory> <member>...

Each lands in the directory under its last name. There is no unzip in every
build image, and Python is what the table check needs already.
"""

import os
import sys
import zipfile

archive, directory = sys.argv[1:3]
with zipfile.ZipFile(archive) as source:
    for member in sys.argv[3:]:
        path = os.path.join(directory, os.path.basename(member))
        with open(path, "wb") as out:
            out.write(source.read(member))
