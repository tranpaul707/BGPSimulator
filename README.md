# BGP Simulator (CSE3150 Course Project)

## Overview

This project implements a full BGP (Border Gateway Protocol) simulator based on the specifications provided in the CSE3150 course project. The simulator reconstructs Internet-scale routing behavior using CAIDA AS-relationship data, BGP announcement propagation rules, and optional ROV (Route Origin Validation) filtering.

The final output is a CSV file containing, for every AS in the graph, the prefixes it learns and the AS-Paths associated with those prefixes. This mirrors how real networks make routing decisions and how CDNs (like Cloudflare) optimize traffic flow.
