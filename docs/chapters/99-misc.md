# Misc


sphinx-autobuild docs docs/_build/html

sphinx-autobuild --host 0.0.0.0 --port 8000 docs docs/_build/html

sudo ufw allow from 192.168.1.0/24 to any port 8000 proto tcp
sudo ufw delete allow from 192.168.1.0/24 to any port 8000 proto tcp

sudo ufw status numbered
sudo ufw delete <number></number>

Sphinx supports:

Code	Tool	How it works
Python	sphinx.ext.autodoc (built in) + napoleon	Imports your code and builds pages from docstrings
Python	sphinx-autoapi	Same idea, but reads the source without importing it
C/C++	Doxygen + breathe	Doxygen parses the code, Sphinx displays it in your theme

The gain is computed by {py:func}`pendulum.control.lqr_gain`.

``````{literalinclude} ../../src/pendulum/control.py
:pyobject: lqr_gain
```


```{note}
This is a note.
```

```{warning}
This is a warning.
```

| Signal | Voltage |
| --- | --- |
| Encoder | 5 V |

```mermaid
flowchart LR
    PSU[Power supply] --> O[ODrive] --> M[Motor]
```