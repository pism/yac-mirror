# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

import logging

import numpy as np
import matplotlib
import matplotlib.pyplot as plt
import matplotlib.patches
import cartopy.crs as ccrs
import cartopy.geodesic as cgeo
import cartopy.feature as cfeature

logger = logging.getLogger(__name__)

def get_projection(projection, center):
    """Create a Cartopy projection centered at the specified location.

    Args:
        projection: One of 'orthographic', 'stereographic', or 'platecarree'
        center: Tuple of (lon, lat) in degrees

    Returns:
        Cartopy projection object
    """
    projection_map = {
        "orthographic": lambda: ccrs.Orthographic(*center),
        # Stereographic takes (central_latitude, central_longitude), so reverse center
        "stereographic": lambda: ccrs.Stereographic(*center[::-1]),
        "platecarree": lambda: ccrs.PlateCarree(center[0]),
    }

    if projection not in projection_map:
        raise ValueError(
            f"Projection {projection!r} not supported. "
            f"Choose from: {list(projection_map.keys())}"
        )

    return projection_map[projection]()


def transform_and_filter_points(ax, lon, lat):
    """Transform points to projection and filter those outside extent.

    Args:
        ax: Matplotlib axes object with Cartopy projection
        lon: Longitude array, shape (n_cells, ...)
        lat: Latitude array, shape (n_cells, ...)

    Returns:
        Tuple of (x, y, cell_mask) where x and y are filtered coordinates
        and cell_mask indicates which cells are in the extent
    """
    # Handle fill values - convert to NaN for proper handling
    fmax = np.finfo(lon.dtype).max
    lon = np.where(lon == fmax, np.nan, lon)
    lat = np.where(lat == fmax, np.nan, lat)

    # Transform to projection coordinates
    p = ax.projection.transform_points(ccrs.PlateCarree(), lon, lat)
    x, y = p[..., 0], p[..., 1]

    # Filter cells that are outside of the extent
    extent = ax.get_extent()
    mask = (x > extent[0]) * (x < extent[1]) * (y > extent[2]) * (y < extent[3])
    cell_mask = np.any(mask, axis=tuple(range(1, lon.ndim)))

    return x[cell_mask, ...], y[cell_mask, ...], cell_mask


def geod_circle(lon0, lat0, radius_m, margin=0.02):
    """Calculate map extent from a geodesic circle with margin.

    Args:
        lon0: Center longitude in degrees
        lat0: Center latitude in degrees
        radius_m: Radius in meters
        margin: Fractional margin to add around the circle (default: 0.02 = 2%)

    Returns:
        ndarray of shape (2, n_samples) with columns [lon, lat] in degrees
    """
    geod = cgeo.Geodesic()
    return np.stack(
        geod.circle(lon=lon0, lat=lat0, radius=radius_m, n_samples=45), axis=-1
    )


def compute_center(polygon_lon, polygon_lat):
    """Compute the geographic center of a polygon.

    Args:
        polygon_lon: Longitude coordinates of the polygon vertices
        polygon_lat: Latitude coordinates of the polygon vertices

    Returns:
        Tuple of (center_lon, center_lat) in degrees
    """
    # transform to xyz
    x = np.cos(np.radians(polygon_lat)) * np.cos(np.radians(polygon_lon))
    y = np.cos(np.radians(polygon_lat)) * np.sin(np.radians(polygon_lon))
    z = np.sin(np.radians(polygon_lat))

    # compute mean
    c = np.mean(x), np.mean(y), np.mean(z)

    # transform back
    lon = np.degrees(np.arctan2(c[1], c[0]))
    hyp = np.sqrt(c[0] ** 2 + c[1] ** 2)
    lat = np.degrees(np.arctan2(c[2], hyp))

    return np.stack([lon, lat])


def setup_figure(
    projection, center=None, radius=0, focus_points=None, coast_res="110m"
):
    """Create a figure with map projection and features.

    Args:
        projection: Projection type ('orthographic', 'stereographic', 'platecarree')
        center: Tuple of (lon, lat) in degrees
        radius: Radius in km for the extent
        focus_points: Points that should be contained in the extent (lon-lat in degrees)
        coast_res: Coastline resolution ('10m', '50m', '110m') or None to disable

    Returns:
        Tuple of (fig, ax)
    """

    if center is None:
        if focus_points is not None:
            center = compute_center(focus_points[0, ...], focus_points[1, ...])
            logger.debug(
                f"Computed center from focus points: {center[0]:.2f}°E, {center[1]:.2f}°N"
            )
        else:
            center = (0, 0)
            logger.debug("Using default center: 0°E, 0°N")

    proj = get_projection(projection, center)
    fig = plt.figure(figsize=(10, 10))
    ax = fig.add_subplot(1, 1, 1, projection=proj)
    ax.set_global()
    ax.autoscale(False)

    if focus_points is None and radius > 0:
        radius_m = radius * 1000
        logger.debug(f"Creating focus region with radius {radius_m / 1000:.1f} km")
        focus_points = geod_circle(center[0], center[1], radius_m)

    if focus_points is not None:
        p = proj.transform_points(
            ccrs.PlateCarree(), focus_points[0, ...], focus_points[1, ...]
        )
        x = p[..., 0]
        y = p[..., 1]

        x_min, x_max = x.min(), x.max()
        y_min, y_max = y.min(), y.max()

        dx = (x_max - x_min) * 0.5
        dy = (y_max - y_min) * 0.5
        ext = [x_min - dx, x_max + dx, y_min - dy, y_max + dy]

        try:
            logger.info(f"setting extent to {ext}")
            ax.set_extent(ext, crs=proj)
        except ValueError:
            logger.info("Cannot set extent. Falling back to global")
            ax.set_global()
        logger.debug(
            f"Map extent: x=[{ext[0]:.0f}, {ext[1]:.0f}], y=[{ext[2]:.0f}, {ext[3]:.0f}]"
        )

    ax.set_facecolor("#9ddbff")

    if coast_res:
        logger.debug(f"Adding coastlines with {coast_res} resolution")
        feature = cfeature.NaturalEarthFeature(
            name="land",
            category="physical",
            scale=coast_res,
            edgecolor="#000000",
            facecolor="#cbe7be",
        )
        ax.add_feature(feature, zorder=0)

    ax.gridlines(draw_labels=True, alpha=0)

    return fig, ax


def plot_grid_edges_in_ax(ax, clo, cla, plot_kwargs):
    """Plot grid cell edges on a map axis.

    Args:
        ax: Matplotlib axes object with Cartopy projection
        clo: Corner longitudes array, shape (n_cells, n_corners)
        cla: Corner latitudes array, shape (n_cells, n_corners)
        plot_kwargs: Keyword arguments to pass to ax.plot()
    """
    clo, cla, cell_mask = transform_and_filter_points(ax, clo, cla)
    ncells = clo.shape[0]
    logger.debug(f"Plotting {ncells} cells in view")
    if ncells > 1000:
        logger.warning(f"You are trying to plot {ncells:,} cells. This may take a while.")

    # Count valid nodes per cell (non-NaN values)
    n_nodes_per_cell = np.sum(~np.isnan(clo), axis=1)

    # Wrap around: add extra column and set it to first node where appropriate
    clo = np.hstack([clo, np.full((clo.shape[0], 1), np.nan)])
    cla = np.hstack([cla, np.full((cla.shape[0], 1), np.nan)])

    # For each cell, wrap the last valid node back to the first node
    first_unset_index_mask = (
        np.arange(clo.shape[1], dtype=int)[None, :] == n_nodes_per_cell[:, None]
    )
    clo = np.where(first_unset_index_mask, clo[:, 0:1], clo)
    cla = np.where(first_unset_index_mask, cla[:, 0:1], cla)

    # Create edges by stacking consecutive points
    edges_lon = np.stack([clo[:, :-1].ravel(), clo[:, 1:].ravel()])
    edges_lat = np.stack([cla[:, :-1].ravel(), cla[:, 1:].ravel()])

    logger.debug(f"Plotting {edges_lon.shape[1]} edges")
    # clo and cla are already in projection coordinates after transform_and_filter_points
    ax.plot(edges_lon, edges_lat, **plot_kwargs)


def add_label_in_extent(ax, lon, lat, labels, text_args, toggle_key, transform=True):
    """
    Add labels to a matplotlib plot at specified longitude and latitude coordinates.

    Args:
        ax: Matplotlib axes object.
        lon: Array of longitude values.
        lat: Array of latitude values.
        labels: Array of label strings to display.
        text_args: Dictionary of text properties (e.g., font size, color).
        toggle_key: Key to toggle label visibility.
        transform: If True, apply coordinate transformation (default: True).

    Returns:
        List of matplotlib text artists added to the plot.
    """
    if transform:
        x, y, mask = transform_and_filter_points(ax, lon, lat)
    else:
        # Coordinates are already in projection (data) units — no transformation needed.
        # ax.text() uses data coordinates by default, which is correct here.
        x, y, mask = lon, lat, slice(None)
    labels = labels[mask]
    artists = []

    def toggle_labels(event):
        if event.key == toggle_key:
            if not artists:
                for xx, yy, ll in zip(x, y, labels):
                    artists.append(
                        ax.text(xx, yy, ll, ha="center", va="center", zorder=100, **text_args)
                    )
            toggle_labels.label_visibility ^= True
            for label in artists:
                label.set_visible(toggle_labels.label_visibility)
            ax.figure.canvas.draw_idle()

    toggle_labels.label_visibility = False
    ax.figure.canvas.mpl_connect("key_press_event", toggle_labels)
    return artists


def _add_weight_tooltip(ax, src_x, src_y, uv_x, uv_y, weights, src_ids, tgt_ids):
    """Attach a hover tooltip that shows the weight of the nearest arrow.

    The tooltip appears when the cursor hovers over an arrow and disappears
    when the cursor moves away. Uses invisible lines along each arrow for
    hit-testing via matplotlib's built-in contains().

    Args:
        ax: Matplotlib axes with the quiver plot
        src_x: X coordinates of arrow tails (projection units)
        src_y: Y coordinates of arrow tails (projection units)
        uv_x: X components of arrow vectors (projection units)
        uv_y: Y components of arrow vectors (projection units)
        weights: Weight value for each arrow
        src_ids: Global source ID for each arrow
        tgt_ids: Global target ID for each arrow
    """
    if len(weights) == 0:
        return

    tgt_x = src_x + uv_x
    tgt_y = src_y + uv_y

    wlines = ax.plot(
        np.vstack([src_x, tgt_x]),
        np.vstack([src_y, tgt_y]),
        color="white",
        alpha=0.0,
        zorder=10,
    )

    annotation = ax.annotate(
        text="",
        xy=(0, 0),
        xytext=(15, 15),
        textcoords="offset points",
        bbox={"boxstyle": "round", "fc": "w"},
        arrowprops={"arrowstyle": "->"},
        zorder=9999,
    )
    annotation.set_visible(False)

    def on_mouse_move(event):
        if event.inaxes != ax:
            if annotation.get_visible():
                annotation.set_visible(False)
                ax.figure.canvas.draw_idle()
            return

        for i, line in enumerate(wlines):
            if line.contains(event)[0]:
                annotation.xy = (event.xdata, event.ydata)
                annotation.set_text(
                    f"src: {src_ids[i]}\ntgt: {tgt_ids[i]}\nweight: {weights[i]:.6g}"
                )
                annotation.set_visible(True)
                ax.figure.canvas.draw_idle()
                return

        if annotation.get_visible():
            annotation.set_visible(False)
            ax.figure.canvas.draw_idle()

    ax.figure.canvas.mpl_connect("motion_notify_event", on_mouse_move)


def plot_fixed_values(ax, tgt_coords, tgt_ids, fixed_values):
    """Plot target points that receive a fixed value instead of interpolated weights.

    Each distinct fixed value gets its own scatter marker with a text label
    showing the value.  Points are drawn at higher zorder than grid edges so
    they are visible on top of the grid.

    Args:
        ax: Matplotlib axes object with Cartopy projection
        tgt_coords: Target grid coordinates, shape (2, n) as [lon, lat]
        tgt_ids: Target grid global IDs, shape (n,)
        fixed_values: List of (value, dst_address_array) tuples as returned by
            load_weight_file().  dst_address values are 1-indexed global IDs.
    """
    if not fixed_values:
        return

    colors = matplotlib.cm.tab10.colors
    markers = ["o", "s", "^", "D", "v", "<", ">", "p", "*", "h"]

    for i, (value, dst_addresses) in enumerate(fixed_values):
        color = colors[i % len(colors)]
        marker = markers[i % len(markers)]

        # dst_addresses are 1-indexed global IDs → convert to 0-based for lookup
        sorter = np.argsort(tgt_ids)
        # tgt_ids may be non-contiguous; searchsorted finds the position
        idx_in_sorted = np.searchsorted(tgt_ids, dst_addresses - 1, sorter=sorter)
        idx_in_sorted = np.clip(idx_in_sorted, 0, len(sorter) - 1)
        tgt_idx = sorter[idx_in_sorted]

        lon = tgt_coords[0, tgt_idx]
        lat = tgt_coords[1, tgt_idx]

        x, y, pt_mask = transform_and_filter_points(
            ax, lon[np.newaxis, :], lat[np.newaxis, :]
        )

        if len(x) > 0:
            x = x[0]
            y = y[0]

            n_visible = len(x)
            logger.info(f"Fixed value {value:.6g}: {n_visible} target points in view")

            if n_visible == 0:
                continue

            ax.scatter(
                x,
                y,
                marker=marker,
                color=color,
                s=60,
                zorder=20,
                label=f"fixed={value:.6g}",
            )


def plot_weights(
    ax,
    source_coords,
    source_ids,
    target_coords,
    target_ids,
    source_address,
    target_address,
    weights,
):
    """Plot arrows showing interpolation weights from source to target points.

    Args:
        ax: Matplotlib axes object with projection
        source_coords: Source coordinates, shape (2, n) as [lon, lat]
        source_ids: Source point IDs
        target_coords: Target coordinates, shape (2, n) as [lon, lat]
        target_ids: Target point IDs
        source_address: Array of source addresses (1-indexed)
        target_address: Array of target addresses (1-indexed)
        weights: Array of interpolation weights
    """
    logger.debug("Transforming source and target coordinates to projection")
    # Addresses are 1-indexed, convert to 0-indexed (in theory)
    sorter = np.argsort(source_ids)
    src_idx = sorter[np.searchsorted(source_ids, source_address - 1, sorter=sorter)]

    src_x, src_y, src_m = transform_and_filter_points(
        ax, source_coords[0, src_idx], source_coords[1, src_idx]
    )

    sorter = np.argsort(target_ids)
    tgt_idx = sorter[np.searchsorted(target_ids, target_address - 1, sorter=sorter)]
    tgt_x, tgt_y, tgt_m = transform_and_filter_points(
        ax, target_coords[0, tgt_idx], target_coords[1, tgt_idx]
    )

    # Keep only links where both endpoints are inside the current view extent.
    # Indexing src_x (length=sum(src_m)) with tgt_m[src_m] is equivalent to
    # applying the combined mask src_m & tgt_m, without re-transforming all N points.
    both_among_src = tgt_m[
        src_m
    ]  # within src-visible links, which are also tgt-visible
    both_among_tgt = src_m[
        tgt_m
    ]  # within tgt-visible links, which are also src-visible
    src_x = src_x[both_among_src]
    src_y = src_y[both_among_src]
    tgt_x = tgt_x[both_among_tgt]
    tgt_y = tgt_y[both_among_tgt]

    num_visible = src_x.shape[0]
    logger.info(f"Plotting {num_visible} weight arrows in visible extent")

    uv_x = tgt_x - src_x
    uv_y = tgt_y - src_y

    norm = matplotlib.colors.Normalize()
    cm = matplotlib.cm.Oranges

    visible_mask = src_m & tgt_m
    w = weights[visible_mask, 0]
    visible_src_ids = source_address[visible_mask] - 1
    visible_tgt_ids = target_address[visible_mask] - 1

    if len(w) > 0:
        logger.debug(f"Visible weight range: [{w.min():.6f}, {w.max():.6f}]")

    ax.quiver(
        src_x,
        src_y,
        uv_x,
        uv_y,
        angles="xy",
        scale_units="xy",
        scale=1,
        color=cm(norm(w)),
        zorder=10,
    )

    sm = matplotlib.cm.ScalarMappable(cmap=cm, norm=norm)
    sm.set_array([])
    clb = plt.colorbar(sm, ax=ax)
    clb.ax.zorder = -1

    add_label_in_extent(
        ax,
        src_x + 0.5 * uv_x,
        src_y + 0.5 * uv_y,
        [f"{wi:.3e}" for wi in w],
        {"color": "black", "visible": False},
        "W",
        transform=False,
    )

    _add_weight_tooltip(
        ax, src_x, src_y, uv_x, uv_y, w, visible_src_ids, visible_tgt_ids
    )


def add_keybinding_legend(ax, entries):
    """Add a keybinding legend to the lower-left corner of the figure.

    Collects any existing labelled artists from *ax* (e.g. fixed-value
    scatter points) and appends the keybinding entries.  Uses a
    figure-level legend so it is not clipped by the Cartopy axes outline.

    Args:
        ax: Matplotlib axes whose labelled artists are included.
        entries: List of ``(key, description)`` or ``(key, description, color)``
            tuples.  When a color is supplied the entry gets a colored swatch.
    """
    if not entries:
        return

    existing_handles, existing_labels = ax.get_legend_handles_labels()

    handles = list(existing_handles)
    labels = list(existing_labels)
    for entry in entries:
        key, description = entry[0], entry[1]
        color = entry[2] if len(entry) > 2 else None
        handle = matplotlib.patches.Patch(
            color=color if color is not None else "none", linewidth=2, label="foo"
        )
        handles.append(handle)
        labels.append(f"{key}  {description}")

    leg = ax.figure.legend(
        handles,
        labels,
        loc="lower left",
        bbox_to_anchor=(0.01, 0.01),
        prop={"size": 9, "family": "monospace"},
        framealpha=0.7,
        handlelength=1.0,
        handleheight=0.8,
    )
    leg.set_zorder(200)


def load_grid(filenames, grid_name, loc, ranks=None):
    """Load grid coordinates, IDs, and core mask from a YAC debug grid file.

    Searches *filenames* in order and returns data from the first file
    that contains *grid_name*.

    Args:
        filenames: List of NetCDF file paths to search.
        grid_name: Name of the grid (e.g. ``"icon_atm"``).
        loc: Location type — ``"CELL"`` or ``"CORNER"``.

    Returns:
        Tuple of ``(corner_coords, coords, ids, core_mask)`` where

        - ``corner_coords`` has shape ``(2, n_cells, n_corners)``
        - ``coords`` has shape ``(2, n)``
        - ``ids`` has shape ``(n,)`` (or ``(n, nv)`` for CORNER)
        - ``core_mask`` is a boolean array of shape ``(n,)``, ``True`` for
          core (owned) cells and ``False`` for halo cells.  All-``True``
          when no mask variable is present.

    Raises:
        RuntimeError: When *grid_name* is not found in any of *filenames*.
        ValueError: When *loc* is not ``"CELL"`` or ``"CORNER"``.
    """
    import netCDF4

    logger.info(f"Loading grid '{grid_name}' with location '{loc}'")
    for filename in filenames:
        logger.debug(f"Searching for grid in file: {filename}")
        try:
            with netCDF4.Dataset(filename, mode="r") as gf:
                required_vars = [f"{grid_name}.clo", f"{grid_name}.cla"]
                if not all(var in gf.variables for var in required_vars):
                    logger.debug(f"Grid '{grid_name}' not found in {filename}")
                    continue

                if ranks is not None:
                    rnk = gf[f"{grid_name}.rnk"]
                    rnk_mask = np.isin(rnk, ranks)
                    if np.sum(rnk_mask) == 0:
                        logger.warn(f"No cells for {ranks=} found.")
                else:
                    rnk_mask = Ellipsis

                logger.info(f"Found grid '{grid_name}' in {filename}")
                corner_coords = np.stack(
                    [gf[f"{grid_name}.clo"][rnk_mask], gf[f"{grid_name}.cla"][rnk_mask]]
                )

                if loc == "CELL":
                    coords = np.stack([gf[f"{grid_name}.lon"][rnk_mask], gf[f"{grid_name}.lat"][rnk_mask]])
                    gid_var_name = f"{grid_name}.gid"
                    assert gid_var_name in gf.variables, "Cannot load global cell indices."
                    ids = np.asarray(gf[gid_var_name][rnk_mask])
                    mask_var_name = f"{grid_name}.cmk"
                    if mask_var_name in gf.variables:
                        core_mask = np.asarray(gf[mask_var_name][rnk_mask]).astype(bool)
                        logger.info(
                            f"Core mask: {np.sum(core_mask)} core, "
                            f"{np.sum(~core_mask)} halo cells"
                        )
                    else:
                        core_mask = np.ones(len(ids), dtype=bool)
                        logger.debug("No core mask — treating all cells as core")
                    logger.info(f"Loaded {len(ids)} cells")
                    return corner_coords, coords, ids, core_mask

                elif loc == "CORNER":
                    vgid_var_name = f"{grid_name}.vgid"
                    assert vgid_var_name in gf.variables, "Cannot load global corner indices"
                    ids = np.asarray(gf[vgid_var_name][rnk_mask])
                    logger.info(f"{ids.shape=}")
                    ids, idx = np.unique(ids, return_index=True)
                    mask_var_name = f"{grid_name}.vcmk"
                    if mask_var_name in gf.variables:
                        raw = np.asarray(gf[mask_var_name][idx][rnk_mask])
                        valid = raw != np.iinfo(np.int32).max
                        core_mask = np.any(raw * valid > 0, axis=1).astype(bool)
                        logger.info(
                            f"Core mask: {np.sum(core_mask)} core, "
                            f"{np.sum(~core_mask)} halo corners"
                        )
                    else:
                        core_mask = np.ones(corner_coords.shape[1], dtype=bool)
                        logger.debug("No core mask — treating all corners as core")
                    logger.info(f"Loaded {ids.shape[0]} corners")
                    logger.info(f"{corner_coords.shape=}")
                    logger.info(f"{idx.dtype=}")
                    return corner_coords, np.stack([corner_coords[0,...].flatten()[idx],
                                                    corner_coords[1,...].flatten()[idx]]), ids, core_mask

                else:
                    raise ValueError(
                        f"Location {loc!r} not supported. Use 'CELL' or 'CORNER'."
                    )

        except OSError as e:
            logger.debug(f"Could not open {filename}: {e}")
            continue

    raise RuntimeError(
        f"Grid '{grid_name}' not found in any of the provided grid files"
    )
