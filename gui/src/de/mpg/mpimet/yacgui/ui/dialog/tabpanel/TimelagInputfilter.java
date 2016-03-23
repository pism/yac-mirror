package de.mpg.mpimet.yacgui.ui.dialog.tabpanel;

import javax.swing.text.BadLocationException;

import java.util.regex.Matcher;
import java.util.regex.Pattern;

import javax.swing.text.AttributeSet;
import javax.swing.text.DocumentFilter;



public class TimelagInputfilter extends DocumentFilter {

	  private Pattern pattern;
	  private String  newStr;

	    public TimelagInputfilter(String pat) {
	        pattern = Pattern.compile(pat);
	    }

	    public void insertString(FilterBypass fb, int offset, String string, AttributeSet attr)
	            throws BadLocationException {
	    	if(offset == 0)
	    		newStr = string + fb.getDocument().getText(0, fb.getDocument().getLength());
	    	else
	    		newStr = fb.getDocument().getText(0, fb.getDocument().getLength()) + string;
	    	
	        Matcher m = pattern.matcher(newStr);
	        if(m.matches())
	        {
		        replace(fb,offset,fb.getDocument().getLength(),null,attr);
	        }
	        else {
	        	super.insertString(fb, offset, string, attr); 
	        }
	    }

	    public void replace(FilterBypass fb, int offset,
	                        int length, String string, AttributeSet attr) throws
	            BadLocationException {

	        if(length > 0) fb.remove(offset, length);
	        insertString(fb, offset, string, attr);
	    }
}