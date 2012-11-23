/**
 * @file ConnectionsGlassPane.java
 *
 * @copyright Copyright  (C)  2013 Teresa Holfeld <teresa.holfeld@zmaw.de>
 *
 * @version 1.0
 * @author Teresa Holfeld <teresa.holfeld@zmaw.de>
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/>.
 */

package gui;

import java.awt.Graphics;
import java.util.ArrayList;
import java.util.Iterator;
import java.util.List;

import javax.swing.JComponent;

/**
 * GlassPane of CouplingGui. Connection lines are drawn on this.
 */
public class ConnectionsGlassPane extends JComponent {

	private static final long serialVersionUID = -44283032161666229L;
	
	private final List<Line> lines = new ArrayList<Line>();
	
	/**
	 * Add line to GlassPane and draw it.
	 * 
	 * @param x1 x of first point
	 * @param y1 y of first point
	 * @param x2 x of second point
	 * @param y2 y of second point
	 */
	public void addLine(int x1, int y1, int x2, int y2) {
        this.lines.add(new Line(x1, y1, x2, y2));
        this.repaint();
    }
	
	/**
	 * @return all Lines on GlassPane
	 */
	public List<Line> getLines() {
		return lines;
	}
	
	/**
	 * If a line starts or ends at this point, remove it from GlassPane.
	 * 
	 * @param x of first or second point
	 * @param y of first or second point
	 */
	public void removeLinesAt(int x, int y) {
		Iterator<Line> iterator = lines.iterator();
		while (iterator.hasNext()) {
			if (iterator.next().hasPoint(x, y)) {
				iterator.remove();
			}
		}
		this.repaint();
	}

	/**
	 * Paint GlassPane with all specified lines.
	 */
	/* (non-Javadoc)
	 * @see javax.swing.JComponent#paintComponent(java.awt.Graphics)
	 */
	@Override
	protected void paintComponent(Graphics graphics) {
		super.paintComponent(graphics);
        for(final Line l : lines) {
            l.paint(graphics);
        }
	}
	
	/**
	 * Representation of connection line on GlassPane.
	 */
	public static class Line {
		
	    public final int x1;
	    public final int x2;
	    public final int y1;
	    public final int y2;
	    
	    /**
	     * @param x1 x of first point
	     * @param y1 y of first point
	     * @param x2 x of second point
	     * @param y2 y of second point
	     */
	    public Line(int x1, int y1, int x2, int y2) {
	        this.x1 = x1;
	        this.x2 = x2;
	        this.y1 = y1;
	        this.y2 = y2;
	    }
	    
	    /**
	     * Draw this line.
	     */
	    public void paint(Graphics g) {
	        g.drawLine(x1, y1, x2, y2);
	    }
	    
	    /**
	     * @param x of start or end point
	     * @param y of start or end point
	     * @return true if position is end or start point of this line
	     */
	    public boolean hasPoint(int x, int y) {
	    	if ((x1 == x && y1 == y) || (x2 == x && y2 == y)) {
	    		return true;
	    	}
	    	return false;
	    }
	}
}
