# OceanFlow Module

Description of the OceanFlow module

## Processors

- **Ocean Raycaster**: raycasts a NEMO/ORCA temporal volume mapped onto a sphere. The ORCA grid
  lookup is done analytically in the shader, see `glsl/orca_inverse.glsl` and
  `scripts/readme_orca_inverse.md`. The grid indices refer to the full ORCA grid; when only a
  sub-region is loaded, link the `region` property (start/stride along i and j, the size comes from
  the volume) from the `selection` of the ORCA Region Selector so that sample positions map into
  the loaded sub-volume (`orcaIJToRegionTextureXY` in `glsl/orca_util.glsl`).
- **ORCA Region Selector**: port-less utility that turns a latitude/longitude region into ORCA grid
  index ranges (`hdf5::DimSelectionProperty`), so only the visible part of a dataset has to be
  loaded. Its `latitude`/`longitude` use the same convention as the entry/exit sphere of the Ocean
  Raycaster (north along +z, longitude from the x axis, which is how `glsl/orca_util.glsl` maps the
  ocean onto the sphere), so link them directly. Link `selection` to the `region` of the Ocean
  Raycaster and `selection.x`/`selection.y` to the first two dimension selections of the HDF5 To
  Temporal Volume. Note that the index `i = 0` column lies on the 72.9°E meridian; a region
  crossing it selects all columns since one HDF5 hyperslab cannot wrap around. The C++ side of the
  mapping is `orca::latLonRangeToIndexRegion` in `include/inviwo/oceanflow/orcaregion.h`.

## References

- [NEMO high-res nested grid documentation](https://www.surf-platform.org/docs/surf_nemo/latest/grid/)
- curvilinear grid in NEMO created with `gridgen` [docs](https://forge.nemo-ocean.eu/nemo/nemo/-/tree/main/tools/GRIDGEN)

- [Tripolar model grid](https://cds.climate.copernicus.eu/datasets/reanalysis-oras5?tab=overview)
- [NEMO user guide](https://sites.nemo-ocean.io/user-guide/setup.html)
- [NEMO ORCA grid example](https://neutralnemo.readthedocs.io/en/latest/orcaexample.html)
- [ORCA Use of NCL to visualize Tripole grids (ORCA, CICE, etc.)](https://www.ncl.ucar.edu/Applications/orca.shtml)
- Bathymetry
    - [GEBCO gridded bathymetry](https://www.gebco.net/data-products/gridded-bathymetry-data)
    - [A global ocean mesh to overcome the North Pole singularityClimate Dynamics](https://link.springer.com/article/10.1007/BF00211684)
    - [NASA bathymetry datasets](https://neo.gsfc.nasa.gov/view.php?datasetId=GEBCO_BATHY), 
    - https://neo.gsfc.nasa.gov/servlet/RenderData?si=189313&cs=rgb&format=FLOAT.TIFF&width=7200&height=3600

- An Ocean in Motion: NASA's Mesmerizing View of Earth's Underwater Highways
  https://www.youtube.com/watch?v=R5-s6O8qyvE
