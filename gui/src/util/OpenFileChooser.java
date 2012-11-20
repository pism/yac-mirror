/**
 * @file OpenFileChooser.java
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

package util;

import java.io.File;

import javax.swing.JFileChooser;
import javax.swing.JPanel;
import javax.swing.filechooser.FileFilter;
import javax.swing.filechooser.FileNameExtensionFilter;

/**
 * File chooser for opening XML files.
 */
public class OpenFileChooser {
	
	private static final String FILTER_DESCRIPTION = "XML files";
	private static final String FILTER_FILE_EXTENSION = "xml";
	
	private JPanel parentPanel;
	
	/**
	 * @param parent JPanel that opens dialog window with JFileChooser
	 */
	public OpenFileChooser(JPanel parent) {
		parentPanel = parent;
	}
	
	/**
	 * Creates JFileChooser.<br>
	 * 
	 * Filters files with '.xml' extension.
	 * 
	 * @return File chosen by user
	 */
	public File chooseFile() {
		JFileChooser fileChooser = new JFileChooser();
		FileFilter filter = new FileNameExtensionFilter(FILTER_DESCRIPTION, 
				FILTER_FILE_EXTENSION);
		fileChooser.addChoosableFileFilter(filter);
		int status = fileChooser.showOpenDialog(parentPanel);
		File file = null;
		if (status == JFileChooser.APPROVE_OPTION) {
			file = fileChooser.getSelectedFile();
		}
		return file;
	}

}
