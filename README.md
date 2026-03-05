# Mbed Libraries

Mbed OS-based peripheral libraries.

## Design rules

### Style

- Use upper camel case for the class name;
- Use snake case for the methods and attributes;
- User screaming snake case for constants and definitions;
- Start private attributes with a "_" (underscore).

### Documentation

Documentation of public methods in the header file is mandatory.

### Directories structure

Create a folder with the peripheral name in the repository root. Inside of it,<br>
use `src` and `include` folder scheme.

### Merge requests

All changes should be merged using merge requests and be reviewed by at least<br>
one developer.

### Copyright and authorship

At the top of any file, add the following header stating CNPEM copyright and<br>
authorship.

```
/*
 * Copyright (C) YEAR CNPEM (cnpem.br)
 * Author: FULL NAME <USER.NAME@lnls.br>
 */
```
